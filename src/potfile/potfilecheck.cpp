/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "potfilecheck.h"

#include "appconstants.h"

#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStringList>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <utility>

namespace
{

// Whitespace only, without copying a possibly huge buffer.
bool isBlank(const QByteArray &bytes)
{
    return std::ranges::all_of(
        bytes, [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; });
}

// The head of a stream as text: the diagnostic is capped anyway, so a failed
// query with a huge output is not converted whole on the GUI thread.
QString cappedText(const QByteArray &bytes)
{
    constexpr qsizetype limit = AppConstants::Hashcat::PotfileDiagnosticLimitChars;
    return QString::fromUtf8(bytes.constData(), std::min<qsizetype>(bytes.size(), limit)).trimmed();
}

// hashcat prints human-readable diagnostics to stdout before the --json
// payload. The payload starts at the first line that opens a JSON object;
// everything before it is a diagnostic.
qsizetype jsonPayloadStart(const QByteArray &data)
{
    qsizetype pos = 0;
    while (pos < data.size()) {
        const qsizetype newline = data.indexOf('\n', pos);
        const qsizetype end = newline < 0 ? data.size() : newline;
        qsizetype start = pos;
        while (start < end
               && (data.at(start) == ' ' || data.at(start) == '\t' || data.at(start) == '\r')) {
            ++start;
        }
        if (start < end && data.at(start) == '{') {
            return start;
        }
        if (newline < 0) {
            break;
        }
        pos = newline + 1;
    }
    return data.size();
}

// --left --json emits one object per remaining hash, without an EOL between
// objects for binary hash files. Count top-level objects rather than lines.
int countJsonObjects(const QByteArray &data, bool *malformed)
{
    int count = 0;
    int depth = 0;
    bool inString = false;
    bool escaped = false;

    const qsizetype start = jsonPayloadStart(data);
    if (start >= data.size()) {
        // No JSON payload: diagnostics alone are an empty answer, anything
        // else is unreadable output.
        if (!isBlank(data) && !PotfileShowParser::startsWithDiagnostic(data)) {
            *malformed = true;
        }
        return 0;
    }
    for (qsizetype i = start; i < data.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(data.at(i));
        if (inString) {
            if (escaped) {
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '"') {
                inString = false;
            }
            continue;
        }
        if (c == '"') {
            inString = true;
            continue;
        }
        if (c == '{') {
            ++depth;
            continue;
        }
        if (c == '}') {
            if (depth == 0) {
                *malformed = true;
                return count;
            }
            --depth;
            if (depth == 0) {
                ++count;
            }
            continue;
        }
        if (c == '[') {
            if (depth == 0) {
                *malformed = true;
                return count;
            }
            ++depth;
            continue;
        }
        if (c == ']') {
            if (depth == 0) {
                *malformed = true;
                return count;
            }
            --depth;
            continue;
        }
        if (depth == 0 && std::isspace(c) == 0) {
            *malformed = true;
            return count;
        }
    }

    if (depth != 0 || inString) {
        *malformed = true;
    }
    return count;
}

} // namespace

PotfileCheck::PotfileCheck(QObject *parent, Query query)
    : QObject(parent), m_showTask(nullptr, query), m_leftTask(nullptr, std::move(query))
{
    connect(&m_showTask, &HashcatQueryTask::finished, this, [this](const HashcatResult &result) {
        if (result.canceled) {
            m_result.status = PotfileCheckResult::Status::Canceled;
            finish();
            return;
        }
        if (result.truncated) {
            m_result.status = PotfileCheckResult::Status::ShowFailed;
            m_result.diagnostic = tr("hashcat returned more output than expected.");
            finish();
            return;
        }
        if (result.timedOut || result.exitStatus != QProcess::NormalExit || result.exitCode != 0) {
            failShow(result);
            return;
        }

        startParse(result);
    });

    connect(&m_leftTask, &HashcatQueryTask::finished, this, [this](const HashcatResult &result) {
        if (result.canceled) {
            m_result.status = PotfileCheckResult::Status::Canceled;
            finish();
            return;
        }
        if (result.truncated) {
            m_result.status = PotfileCheckResult::Status::LeftUnknown;
            m_result.left = -1;
            m_result.diagnostic = tr("hashcat returned more output than expected.");
            finish();
            return;
        }
        if (result.timedOut || result.exitStatus != QProcess::NormalExit || result.exitCode != 0) {
            m_result.status = PotfileCheckResult::Status::LeftUnknown;
            m_result.left = -1;
            m_result.diagnostic = diagnosticText(result);
            finish();
            return;
        }

        startLeftCount(result.standardOutput);
    });
}

PotfileCheck::~PotfileCheck()
{
    teardownHashcatQuery(m_cancel, m_parseWatcher, m_leftCountWatcher);
}

void PotfileCheck::start(const QString &hashcatPath, const PotfileQueryInput &input)
{
    // A new check supersedes an in-flight one, the way a reload does for the
    // hash-type list. MainWindow also disables the action while busy.
    m_showTask.invalidate();
    m_leftTask.invalidate();
    resetHashcatQuery(m_cancel, m_parseWatcher, m_leftCountWatcher);

    m_hashcatPath = hashcatPath;
    m_input = input;
    m_result = {};
    m_running = true;
    m_cancel = std::make_shared<std::atomic_bool>(false);

    if (m_hashcatPath.isEmpty()) {
        m_result.status = PotfileCheckResult::Status::ShowFailed;
        m_result.diagnostic = tr("The hashcat path is not configured.");
        finish();
        return;
    }
    if (m_input.hashInput.trimmed().isEmpty()) {
        m_result.status = PotfileCheckResult::Status::ShowFailed;
        m_result.diagnostic = tr("Enter a hash or select a hash file first.");
        finish();
        return;
    }
    // Auto-detect is best-effort: a wrong mode silently miscounts the potfile.
    if (m_input.parse.hashType < 0) {
        m_result.status = PotfileCheckResult::Status::ShowFailed;
        m_result.diagnostic = missingHashTypeMessage();
        finish();
        return;
    }

    // A missing potfile is legal: --show and --left answer with nothing to
    // report, and hashcat 8.1.0 does not create the file for them. An existing
    // FIFO or device would block the query instead.
    if (!m_input.potfilePath.trimmed().isEmpty()) {
        const QFileInfo potfile(PotfileQuery::resolvePath(m_input.potfilePath, m_hashcatPath));
        if (potfile.exists() && !potfile.isFile()) {
            m_result.status = PotfileCheckResult::Status::ShowFailed;
            m_result.diagnostic =
                tr("The potfile path is not a regular file:\n%1").arg(m_input.potfilePath);
            finish();
            return;
        }
    }

    startShow();
}

QString PotfileCheck::missingHashTypeMessage()
{
    return tr("Choose a hash type. Potfile checks need an explicit hash type; Auto-detect is "
              "best-effort and can miscount. Use Tools → Identify Hash if you do not know the "
              "type.");
}

void PotfileCheck::cancel()
{
    m_showTask.cancel();
    m_leftTask.cancel();
    if (m_cancel) {
        m_cancel->store(true);
    }
}

bool PotfileCheck::isRunning() const
{
    return m_running;
}

void PotfileCheck::startShow()
{
    m_showTask.start(m_hashcatPath, PotfileQuery::showArgs(m_input),
                     AppConstants::Hashcat::ShowTimeoutMs);
}

void PotfileCheck::startParse(HashcatResult showResult)
{
    // Parsing runs off the GUI thread. The runner caps the bytes it retains
    // before this point; the entry cap here limits the parsed rows. Both the
    // failure path and the parser share one copy of the output.
    const auto sharedResult = std::make_shared<const HashcatResult>(std::move(showResult));

    m_parseWatcher = std::make_unique<QFutureWatcher<PotfileShowParser::Result>>();
    connect(m_parseWatcher.get(), &QFutureWatcher<PotfileShowParser::Result>::finished, this,
            [this, sharedResult] {
                const PotfileShowParser::Result parsed = m_parseWatcher->result();

                if ((m_cancel && m_cancel->load()) || parsed.canceled) {
                    m_result.status = PotfileCheckResult::Status::Canceled;
                    finish();
                    return;
                }
                if (parsed.totalCount == 0 && parsed.malformedCount > 0) {
                    // No entries and only unrecognized lines is a failed query; known
                    // diagnostics alone are an empty answer.
                    failShow(*sharedResult);
                    return;
                }

                m_result.cracked = parsed.totalCount;
                m_result.totalCount = parsed.totalCount;
                m_result.malformedCount = parsed.malformedCount;
                m_result.entries = parsed.entries;
                startLeft();
            });

    m_parseWatcher->setFuture(QtConcurrent::run([sharedResult, cancel = m_cancel] {
        return PotfileShowParser::parse(sharedResult->outputText(),
                                        AppConstants::Hashcat::PotfileMaxEntries, cancel);
    }));
}

void PotfileCheck::startLeft()
{
    if (m_cancel && m_cancel->load()) {
        m_result.status = PotfileCheckResult::Status::Canceled;
        finish();
        return;
    }

    // Each query gets the full deadline; a slow --show must not eat --left's.
    m_leftTask.start(m_hashcatPath, PotfileQuery::leftArgs(m_input),
                     AppConstants::Hashcat::LeftTimeoutMs);
}

// The object count is one pass over up to the output cap, so it runs in the
// thread pool like the show parse instead of on the GUI thread.
void PotfileCheck::startLeftCount(const QByteArray &output)
{
    m_leftCountWatcher = std::make_unique<QFutureWatcher<LeftCount>>();
    connect(m_leftCountWatcher.get(), &QFutureWatcher<LeftCount>::finished, this, [this] {
        const LeftCount count = m_leftCountWatcher->result();

        if (m_cancel && m_cancel->load()) {
            m_result.status = PotfileCheckResult::Status::Canceled;
            finish();
            return;
        }
        if (count.malformed) {
            m_result.status = PotfileCheckResult::Status::LeftUnknown;
            m_result.left = -1;
            m_result.diagnostic = tr("The remaining hashes could not be parsed.");
            finish();
            return;
        }

        m_result.left = count.remaining;
        m_result.status = PotfileCheckResult::Status::Ok;
        finish();
    });
    m_leftCountWatcher->setFuture(QtConcurrent::run([output] {
        LeftCount count;
        count.remaining = countJsonObjects(output, &count.malformed);
        return count;
    }));
}

void PotfileCheck::finish()
{
    m_running = false;
    emit finished(m_result);
}

void PotfileCheck::failShow(const HashcatResult &result)
{
    m_result.status = PotfileCheckResult::Status::ShowFailed;

    // The phrases hashcat prints are ASCII; scan the raw streams instead of
    // building a string for the whole output.
    const auto mentions = [&result](const QByteArray &phrase) {
        return result.standardOutput.contains(phrase) || result.standardError.contains(phrase);
    };

    if (mentions(QByteArrayLiteral("Please specify the hash-mode"))
        || mentions(QByteArrayLiteral("hash-modes match the structure of your input hash"))) {
        m_result.diagnostic = tr("Choose a hash type.");
    } else if (mentions(QByteArrayLiteral("No hashes loaded"))) {
        m_result.diagnostic = tr("hashcat could not load any hashes from the input.");
    } else if (result.exitCode == 255 && isBlank(result.standardOutput)
               && isBlank(result.standardError)) {
        m_result.diagnostic = tr("hashcat could not parse the input for the selected hash type. "
                                 "Check the hash and the hash type.");
    } else {
        m_result.diagnostic = diagnosticText(result);
    }
    finish();
}

// Redacts both secrets of a --show --json record. A value the byte cap cut in
// half has no closing quote, so it is redacted to the cut as well.
QString redactedHead(QString text)
{
    static const QRegularExpression passwordHex(QStringLiteral(R"("password_hex"\s*:\s*"[^"]*")"));
    static const QRegularExpression usernameHex(QStringLiteral(R"("username_hex"\s*:\s*"[^"]*")"));
    text.replace(passwordHex, QStringLiteral("\"password_hex\": \"<redacted>\""));
    text.replace(usernameHex, QStringLiteral("\"username_hex\": \"<redacted>\""));

    // The unterminated remainder, if the cap landed inside a value.
    static const QRegularExpression passwordCut(QStringLiteral(R"("password_hex"\s*:\s*"[^"]*\z)"));
    static const QRegularExpression usernameCut(QStringLiteral(R"("username_hex"\s*:\s*"[^"]*\z)"));
    text.replace(passwordCut, QStringLiteral("\"password_hex\": \"<redacted>\""));
    text.replace(usernameCut, QStringLiteral("\"username_hex\": \"<redacted>\""));
    return text;
}

QString PotfileCheck::diagnosticText(const HashcatResult &result)
{
    const QString error = redactedHead(cappedText(result.standardError));
    const QString output = redactedHead(cappedText(result.standardOutput));
    QStringList parts;
    if (!error.isEmpty()) {
        parts << error;
    }
    if (!output.isEmpty()) {
        parts << output;
    }
    if (parts.isEmpty()) {
        return tr("hashcat could not query the potfile.");
    }
    QString text = parts.join(QLatin1Char('\n'));

    if (text.size() > AppConstants::Hashcat::PotfileDiagnosticLimitChars) {
        text = text.left(AppConstants::Hashcat::PotfileDiagnosticLimitChars) + QStringLiteral("…");
    }
    return text;
}
