/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "potfileshowparser.h"

#include "potfileencoding.h"

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QStringTokenizer>

#include <algorithm>
#include <array>
#include <optional>

namespace
{

// The field is the hex of the potfile's literal $HEX[…] value. Missing and
// malformed hex are both no value; the caller decides what that means.
std::optional<QString> stringField(const QJsonObject &object, const QString &key)
{
    const QJsonValue value = object.value(key);
    if (!value.isString()) {
        return std::nullopt;
    }

    QByteArray bytes;
    if (!PotfileEncoding::decodeHex(value.toString(), &bytes)) {
        return std::nullopt;
    }
    return QString::fromUtf8(bytes);
}

} // namespace

PotfileShowParser::Result PotfileShowParser::parse(const QString &output, int maxEntries,
                                                   const HashcatRunner::CancelToken &cancel)
{
    Result result;
    const int cap = std::max(0, maxEntries);

    const qsizetype offset = payloadOffset(output);
    if (offset >= output.size()) {
        // No JSON payload: diagnostics alone are an empty answer, anything
        // else is unreadable output.
        if (output.trimmed().isEmpty() || startsWithDiagnostic(output.toUtf8())) {
            return result;
        }
        for (const QStringView line : QStringTokenizer(output, QLatin1Char('\n'))) {
            if (!line.trimmed().isEmpty()) {
                ++result.malformedCount;
            }
        }
        return result;
    }

    const QStringView payload = QStringView(output).mid(offset);
    const QStringTokenizer lines(payload, QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QStringView line : lines) {
        if (cancel && cancel->load()) {
            result.canceled = true;
            return result;
        }
        const QString text = line.trimmed().toString();
        if (text.isEmpty()) {
            continue;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            ++result.malformedCount;
            continue;
        }

        const QJsonObject object = document.object();

        // Binary-hashfile modes report the file name; there is no per-hash
        // identity in hashcat's output for them.
        QJsonValue identityValue = object.value(QStringLiteral("hash_hex"));
        bool hashIsFile = false;
        if (!identityValue.isString()) {
            identityValue = object.value(QStringLiteral("filename_hex"));
            hashIsFile = true;
        }
        if (!identityValue.isString()) {
            ++result.malformedCount;
            continue;
        }

        QByteArray hashBytes;
        if (!PotfileEncoding::decodeHex(identityValue.toString(), &hashBytes)) {
            ++result.malformedCount;
            continue;
        }

        const std::optional<QString> password = stringField(object, QStringLiteral("password_hex"));
        if (!password.has_value()) {
            ++result.malformedCount;
            continue;
        }

        Entry entry;
        // The hash field carries the input text, so a salt with non-UTF-8
        // bytes is replaced with U+FFFD here; a lossless fallback would need
        // one escaping rule shared by display, copy, search and export.
        entry.hash = QString::fromUtf8(hashBytes);
        entry.plain = PotfileEncoding::decodePlain(password.value());
        const std::optional<QString> username = stringField(object, QStringLiteral("username_hex"));
        entry.username = username.value_or(QString());
        entry.emptyPlain = entry.plain.isEmpty();
        entry.encrypted = entry.plain.startsWith(QStringLiteral("$HCENC$"));
        entry.hashIsFile = hashIsFile;

        ++result.totalCount;
        if (result.entries.size() < cap) {
            result.entries.append(entry);
        }
    }

    return result;
}

// hashcat prints human-readable diagnostics to stdout before the --json
// payload. The payload starts at the first line that opens a JSON object;
// everything before it is a diagnostic, including per-line parse warnings
// whose wording changes between hashcat versions.
int PotfileShowParser::payloadOffset(const QString &output)
{
    qsizetype pos = 0;
    while (pos < output.size()) {
        const qsizetype newline = output.indexOf(QLatin1Char('\n'), pos);
        // A final line without a trailing newline must not push past the end.
        const qsizetype end = newline < 0 ? output.size() : newline;
        if (QStringView(output).mid(pos, end - pos).trimmed().startsWith(QLatin1Char('{'))) {
            return static_cast<int>(pos);
        }
        if (newline < 0) {
            break;
        }
        pos = newline + 1;
    }
    return static_cast<int>(output.size());
}

bool PotfileShowParser::startsWithDiagnostic(const QByteArray &output)
{
    static const std::array<QByteArray, 5> prefixes{
        QByteArrayLiteral("Hash parsing error in hashfile:"),
        QByteArrayLiteral("Hashfile '"),
        QByteArrayLiteral("Hash-mode was not specified with -m"),
        QByteArrayLiteral("Found "),
        QByteArrayLiteral("Old potfile detected:"),
    };

    qsizetype pos = 0;
    while (pos < output.size()) {
        const qsizetype newline = output.indexOf('\n', pos);
        const qsizetype end = newline < 0 ? output.size() : newline;
        qsizetype start = pos;
        while (
            start < end
            && (output.at(start) == ' ' || output.at(start) == '\t' || output.at(start) == '\r')) {
            ++start;
        }
        if (start < end) {
            const QByteArrayView line = QByteArrayView(output).mid(start, end - start);
            return std::ranges::any_of(
                prefixes, [&line](const QByteArray &prefix) { return line.startsWith(prefix); });
        }
        if (newline < 0) {
            break;
        }
        pos = newline + 1;
    }
    return false;
}
