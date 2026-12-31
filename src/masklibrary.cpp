/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "masklibrary.h"

#include "appconstants.h"
#include "attackmodeinfo.h"
#include "programdirectory.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QStringList>
#include <QVector>

#include <algorithm>
#include <cstddef>
#include <utility>

namespace
{
int hexDigitValue(QChar c)
{
    const ushort code = c.unicode();
    if (code >= '0' && code <= '9') {
        return code - '0';
    }
    if (code >= 'a' && code <= 'f') {
        return code - 'a' + 10;
    }
    if (code >= 'A' && code <= 'F') {
        return code - 'A' + 10;
    }
    return -1;
}

// ?1 through ?8: the custom charset references. ?0 and ?9 are no tokens.
bool isCustomToken(QChar c)
{
    return c >= QLatin1Char('1') && c <= QLatin1Char('8');
}

bool isBuiltinToken(QChar c)
{
    switch (c.unicode()) {
    case 'l':
    case 'u':
    case 'd':
    case 's':
    case 'a':
    case 'b':
    case 'h':
    case 'H':
        return true;
    default:
        return false;
    }
}

bool isMarker(QChar c)
{
    return c == QLatin1Char('w') || c == QLatin1Char('q');
}

QSet<int> builtinTokenBytes(QChar token);

// The bytes a built-in mask token stands for, as hashcat's mp_expand() adds
// them. An explicit model: the display text of builtinCharsets() is not data
// (?b's "0x00–0xff" and ?a's "?l?u?d?s" are labels).
QSet<int> builtinTokenBytes(QChar token)
{
    static const QHash<QChar, QSet<int>> sets = [] {
        QHash<QChar, QSet<int>> result;
        const auto fromText = [](const char *text) {
            QSet<int> bytes;
            const QByteArray data(text);
            for (const char c : data) {
                bytes.insert(static_cast<unsigned char>(c));
            }
            return bytes;
        };
        result.insert(QLatin1Char('l'), fromText("abcdefghijklmnopqrstuvwxyz"));
        result.insert(QLatin1Char('u'), fromText("ABCDEFGHIJKLMNOPQRSTUVWXYZ"));
        result.insert(QLatin1Char('d'), fromText("0123456789"));
        result.insert(QLatin1Char('h'), fromText("0123456789abcdef"));
        result.insert(QLatin1Char('H'), fromText("0123456789ABCDEF"));
        result.insert(QLatin1Char('s'), fromText(" !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"));
        QSet<int> all = result.value(QLatin1Char('l'));
        all.unite(result.value(QLatin1Char('u')));
        all.unite(result.value(QLatin1Char('d')));
        all.unite(result.value(QLatin1Char('s')));
        result.insert(QLatin1Char('a'), all);
        QSet<int> everyByte;
        for (int i = 0; i < 256; ++i) {
            everyByte.insert(i);
        }
        result.insert(QLatin1Char('b'), everyByte);
        return result;
    }();
    return sets.value(token);
}
} // namespace

MaskLibrary::Preset MaskLibrary::Preset::normalized() const
{
    Preset result = *this;
    if (!result.increment) {
        result.incrementMin = 0;
        result.incrementMax = 0;
        result.incrementInverse = false;
    }
    return result;
}

MaskLibrary::Preset MaskLibrary::presetFromOptions(const HashcatOptions &options,
                                                   const std::array<QString, 8> &charsets)
{
    Preset preset;
    preset.mask = options.mask;
    preset.charsets = charsets;
    preset.increment = options.increment;
    preset.incrementMin = options.incrementMin;
    preset.incrementMax = options.incrementMax;
    preset.incrementInverse = options.incrementInverse;
    return preset;
}

void MaskLibrary::applyPresetToOptions(const Preset &preset, HashcatOptions &options)
{
    options.mask = preset.mask;
    for (std::size_t i = 0; i < options.customCharsets.size(); ++i) {
        const QString &value = preset.charsets.at(i);
        options.customCharsets.at(i).enabled = !value.isEmpty();
        options.customCharsets.at(i).value = value;
    }
    options.increment = preset.increment;
    options.incrementMin = preset.incrementMin;
    options.incrementMax = preset.incrementMax;
    options.incrementInverse = preset.incrementInverse;
}

MaskLibrary::ValidationOptions MaskLibrary::validationOptions(AttackMode mode, bool hexCharset,
                                                              const QString &resolvedHashcatPath,
                                                              bool literalMaskOnly)
{
    const AttackModes::Info &info = AttackModes::of(mode);
    ValidationOptions options;
    options.mode = mode;
    options.hexCharset = hexCharset;
    options.allowMaskFile = !literalMaskOnly && info.usesMaskFile;
    options.allowMarkers = mode == AttackMode::Hybrid;
    options.validateIncrement = info.usesIncrement;
    options.resolvedHashcatPath = resolvedHashcatPath;
    return options;
}

const QList<MaskLibrary::Charset> &MaskLibrary::builtinCharsets()
{
    static const QList<Charset> charsets = {
        {QStringLiteral("?l"), QStringLiteral("abcdefghijklmnopqrstuvwxyz"), QStringLiteral("a-z")},
        {QStringLiteral("?u"), QStringLiteral("ABCDEFGHIJKLMNOPQRSTUVWXYZ"), QStringLiteral("A-Z")},
        {QStringLiteral("?d"), QStringLiteral("0123456789"), QStringLiteral("0-9")},
        {QStringLiteral("?h"), QStringLiteral("0123456789abcdef"), QStringLiteral("0-9a-f")},
        {QStringLiteral("?H"), QStringLiteral("0123456789ABCDEF"), QStringLiteral("0-9A-F")},
        {QStringLiteral("?s"), QStringLiteral(" !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"),
         tr("special characters")},
        {QStringLiteral("?a"), QStringLiteral("?l?u?d?s"), tr("all of the above")},
        {QStringLiteral("?b"), QStringLiteral("0x00–0xff"), tr("all 256 byte values")},
        {QStringLiteral("??"), QStringLiteral("?"), tr("literal question mark")},
    };
    return charsets;
}

QString MaskLibrary::charsetReference()
{
    QStringList lines;
    for (const Charset &charset : builtinCharsets()) {
        lines << QStringLiteral("  %1 = %2 [%3]")
                     .arg(charset.token, charset.characters, charset.range);
    }
    return lines.join(QLatin1Char('\n'));
}

QString MaskLibrary::charsetNotes(AttackMode mode)
{
    QStringList lines;
    lines << tr("?1–?8 insert the custom charsets. Fill a charset row and check it to define it; "
                "a mask that references an empty charset is refused by hashcat.");
    if (mode == AttackMode::Hybrid) {
        lines << tr("?w inserts the wordlist word and ?q a second wordlist word in the Hybrid "
                    "(mask + ?w/?q) mode.");
    }
    if (mode == AttackMode::TokenMask) {
        lines << tr("In Token Mask each mask position holds one whole token from its charset "
                    "instead of one byte, so ?1–?8 are token sets and a value naming a file is "
                    "read as one token per line.");
    }
    return lines.join(QLatin1Char('\n'));
}

const QList<MaskLibrary::Template> &MaskLibrary::templates()
{
    static const QList<Template> entries = [] {
        QList<Template> result;

        const auto add = [&result](TemplateCategory category, const QString &title,
                                   const QString &description, const QString &mask,
                                   const QString &example, std::array<QString, 8> charsets = {},
                                   bool increment = false, int incrementMin = 0,
                                   int incrementMax = 0) {
            result.append({{mask, std::move(charsets), increment, incrementMin, incrementMax},
                           category,
                           title,
                           description,
                           example});
        };

        using Category = TemplateCategory;

        add(Category::Numbers, tr("4-digit PIN"), tr("Every four-digit number from 0000 to 9999."),
            QStringLiteral("?d?d?d?d"), QStringLiteral("1234"));
        add(Category::Numbers, tr("8 digits"), tr("Every eight-digit number."),
            QStringLiteral("?d?d?d?d?d?d?d?d"), QStringLiteral("12345678"));
        add(Category::Numbers, tr("Incrementing PIN"),
            tr("Starts at four digits and grows to eight, using the increment controls."),
            QStringLiteral("?d?d?d?d?d?d?d?d"), QStringLiteral("12345678"), {}, true, 4, 8);

        add(Category::Lowercase, tr("8 lowercase letters"), tr("a–z in eight positions."),
            QStringLiteral("?l?l?l?l?l?l?l?l"), QStringLiteral("password"));

        add(Category::MixedCase, tr("Capitalized word with two digits"),
            tr("An upper-case initial, five lowercase letters and two digits."),
            QStringLiteral("?u?l?l?l?l?l?d?d"), QStringLiteral("Winter24"));

        {
            std::array<QString, 8> charsets;
            charsets.at(0) = QStringLiteral("?u?l?d");
            add(Category::Alphanumeric, tr("6 alphanumeric characters"),
                tr("Any upper-case letter, lower-case letter or digit in six positions, using ?1."),
                QStringLiteral("?1?1?1?1?1?1"), QStringLiteral("Ab1Cd2"), charsets);
        }
        {
            std::array<QString, 8> charsets;
            charsets.at(0) = QStringLiteral("?l?d");
            add(Category::Alphanumeric, tr("8 lowercase letters and digits"),
                tr("Lowercase letters or digits in eight positions, using ?1."),
                QStringLiteral("?1?1?1?1?1?1?1?1"), QStringLiteral("a1b2c3d4"), charsets);
        }

        add(Category::Hexadecimal, tr("8 hex digits"), tr("0–9 and a–f in eight positions."),
            QStringLiteral("?h?h?h?h?h?h?h?h"), QStringLiteral("deadbeef"));

        add(Category::PrefixSuffix, tr("Editable prefix and four digits"),
            tr("A literal prefix followed by four digits. Replace Pass with your own prefix."),
            QStringLiteral("Pass?d?d?d?d"), QStringLiteral("Pass1234"));
        add(Category::PrefixSuffix, tr("Word and four digits"),
            tr("A lowercase word followed by four digits."), QStringLiteral("?l?l?l?l?d?d?d?d"),
            QStringLiteral("word1234"));

        add(Category::Special, tr("Word and a symbol"),
            tr("Four lowercase letters and one symbol."), QStringLiteral("?l?l?l?l?s"),
            QStringLiteral("love!"));

        {
            std::array<QString, 8> charsets;
            charsets.at(0) = QStringLiteral("aeiou?d");
            add(Category::Custom, tr("Vowels and digits"),
                tr("Uses ?1 combining vowels and digits on four positions."),
                QStringLiteral("?1?1?1?1"), QStringLiteral("a1e2"), charsets);
        }

        return result;
    }();
    return entries;
}

MaskLibrary::PathState MaskLibrary::pathState(const QString &value,
                                              const QString &resolvedHashcatPath)
{
    PathState state;
    if (const auto info = ProgramPath::existingForHashcat(value, resolvedHashcatPath)) {
        state.exists = true;
        state.directory = info->isDir();
        state.regularFile = info->isFile();
        state.readable = info->isReadable();
        state.size = info->size();
    }
    return state;
}

namespace
{
struct MaskCheck {
    MaskLibrary::ValidationError error = MaskLibrary::ValidationError::None;
    int charsetIndex = -1;
    QString message;
    std::optional<QList<MaskLibrary::Pattern::Position>> positions;
};

MaskCheck checkMaskSyntax(const QString &mask, const std::array<QString, 8> &charsets,
                          bool hexCharset, bool allowMarkers)
{
    MaskCheck result;
    if (mask.trimmed().isEmpty()) {
        result.error = MaskLibrary::ValidationError::EmptyMask;
        result.message = QCoreApplication::translate("MaskLibrary", "Enter a mask.");
        return result;
    }

    QString error;
    const std::optional<MaskLibrary::Pattern> pattern =
        MaskLibrary::Pattern::parse(mask, &error, allowMarkers);
    if (!pattern) {
        result.error = MaskLibrary::ValidationError::InvalidMask;
        result.message = error;
        return result;
    }
    if (pattern->isEmpty()) {
        result.error = MaskLibrary::ValidationError::EmptyMask;
        result.message = QCoreApplication::translate("MaskLibrary", "Enter a mask.");
        return result;
    }

    result.positions = pattern->positions(hexCharset, &error);
    if (!result.positions) {
        result.error = MaskLibrary::ValidationError::InvalidMask;
        result.message = error;
        return result;
    }
    if (result.positions->size() > MaskLibrary::MaxMaskPositions) {
        result.error = MaskLibrary::ValidationError::MaskTooLong;
        result.message =
            QCoreApplication::translate("MaskLibrary", "The mask has more than %1 positions.")
                .arg(MaskLibrary::MaxMaskPositions);
        return result;
    }

    for (const MaskLibrary::Pattern::Position &position : std::as_const(*result.positions)) {
        if (position.kind != MaskLibrary::Pattern::Position::Kind::Custom) {
            continue;
        }
        const int index = position.token.digitValue() - 1;
        if (index < 0 || static_cast<std::size_t>(index) >= charsets.size()
            || charsets.at(index).isEmpty()) {
            result.error = MaskLibrary::ValidationError::InvalidCharset;
            result.charsetIndex = index;
            result.message = QCoreApplication::translate(
                                 "MaskLibrary", "Custom charset %1 is empty or not enabled.")
                                 .arg(position.token);
            return result;
        }
    }
    return result;
}

enum class TokenMaskCharsetShape : std::uint8_t {
    Valid,
    InvalidToken,
    InvalidHex,
};

// Token Mask inline charsets use the same ?-token grammar as -1..-8, but
// positions hold whole tokens; under --hex-charset only literal text is paired.
TokenMaskCharsetShape scanTokenMaskCharset(const QString &value, bool hexCharset,
                                           QList<int> *references)
{
    if (references) {
        references->clear();
    }
    const QByteArray text = value.toUtf8();
    for (qsizetype pos = 0; pos < text.size();) {
        if (text.at(pos) == '?') {
            if (pos + 1 >= text.size()) {
                return TokenMaskCharsetShape::InvalidToken;
            }
            const QChar next = QLatin1Char(text.at(pos + 1));
            if (next == QLatin1Char('?')) {
                // Literal question mark token.
            } else if (isCustomToken(next)) {
                if (references) {
                    references->append(next.digitValue() - 1);
                }
            } else if (!isBuiltinToken(next)) {
                return TokenMaskCharsetShape::InvalidToken;
            }
            pos += 2;
            continue;
        }
        if (hexCharset) {
            if (pos + 1 >= text.size() || hexDigitValue(QLatin1Char(text.at(pos))) < 0
                || hexDigitValue(QLatin1Char(text.at(pos + 1))) < 0) {
                return TokenMaskCharsetShape::InvalidHex;
            }
            pos += 2;
            continue;
        }
        ++pos;
    }
    return TokenMaskCharsetShape::Valid;
}

// The mask part of one mask-file line, using hashcat's comma/escape split.
QString maskFileLineMask(const QString &line)
{
    qsizetype comma = -1;
    bool escaped = false;
    for (qsizetype i = 0; i < line.size(); ++i) {
        if (escaped) {
            escaped = false;
        } else if (line.at(i) == QLatin1Char('\\')) {
            escaped = true;
        } else if (line.at(i) == QLatin1Char(',')) {
            comma = i;
        }
    }

    const QString field = line.mid(comma + 1);
    QString mask;
    mask.reserve(field.size());
    for (qsizetype i = 0; i < field.size(); ++i) {
        if (field.at(i) == QLatin1Char('\\')) {
            if (i + 1 < field.size()) {
                mask += field.at(++i);
            }
            continue;
        }
        mask += field.at(i);
    }
    return mask;
}

struct MaskFileLines {
    QList<int> positionCounts;
    bool tooLong = false;
};

MaskFileLines maskFileLinePositions(const QString &path, bool hexCharset)
{
    MaskFileLines result;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return result;
    }
    const QByteArray contents = file.readAll();
    qsizetype start = 0;
    while (start <= contents.size()) {
        if (start == contents.size() && start > 0) {
            break;
        }
        qsizetype end = contents.indexOf('\n', start);
        if (end < 0) {
            end = contents.size();
        }
        QByteArray lineBytes = contents.mid(start, end - start);
        start = end + 1;
        while (lineBytes.endsWith('\r')) {
            lineBytes.chop(1);
        }
        if (lineBytes.isEmpty() || lineBytes.front() == '#') {
            continue;
        }

        const QString line = QString::fromUtf8(lineBytes);
        const QString maskText = maskFileLineMask(line);
        QString error;
        const std::optional<MaskLibrary::Pattern> pattern =
            MaskLibrary::Pattern::parse(maskText, &error, /*allowMarkers=*/true);
        if (!pattern) {
            continue;
        }
        const std::optional<QList<MaskLibrary::Pattern::Position>> positions =
            pattern->positions(hexCharset, &error);
        if (!positions) {
            continue;
        }
        if (positions->size() > MaskLibrary::MaxMaskPositions) {
            result.tooLong = true;
            return result;
        }
        result.positionCounts.append(static_cast<int>(positions->size()));
    }
    return result;
}
} // namespace

MaskLibrary::ValidationResult MaskLibrary::validatePreset(const Preset &preset,
                                                          const ValidationOptions &options)
{
    ValidationResult result;
    const auto fail = [&result](ValidationError error, const QString &message,
                                int charsetIndex = -1, const QString &offendingValue = {}) {
        result.error = error;
        result.message = message;
        result.charsetIndex = charsetIndex;
        result.offendingValue = offendingValue;
        return result;
    };

    const PathState maskPath = pathState(preset.mask, options.resolvedHashcatPath);
    if (maskPath.exists) {
        if (!options.allowMaskFile) {
            if (options.mode == AttackMode::TokenMask) {
                return fail(ValidationError::MaskFileNotAllowed,
                            tr("Token Mask does not read a mask file; enter the mask itself."), -1,
                            preset.mask);
            }
            return fail(ValidationError::MaskFileNotAllowed,
                        tr("The mask names an existing file or folder; templates and the builder "
                           "need a literal mask."),
                        -1, preset.mask);
        }
        if (maskPath.directory) {
            return fail(ValidationError::InvalidMaskFile,
                        tr("The mask names a folder; hashcat needs a mask or a mask file."), -1,
                        preset.mask);
        }
        if (!maskPath.regularFile || !maskPath.readable) {
            return fail(ValidationError::InvalidMaskFile,
                        tr("The mask file has to be a readable regular file: %1")
                            .arg(QDir::toNativeSeparators(preset.mask)),
                        -1, preset.mask);
        }
        result.maskIsFile = true;
        for (const QString &charset : preset.charsets) {
            if (!charset.isEmpty()) {
                return fail(
                    ValidationError::MaskFileWithCharset,
                    tr("A mask file cannot be combined with custom charsets; uncheck them."), -1,
                    preset.mask);
            }
        }
        if (options.validateIncrement && preset.increment) {
            const QString incrementError =
                validateIncrementRange(true, preset.incrementMin, preset.incrementMax, -1);
            if (!incrementError.isEmpty()) {
                return fail(ValidationError::InvalidIncrementRange, incrementError);
            }
        }

        const MaskFileLines lines = maskFileLinePositions(
            ProgramPath::forHashcat(preset.mask, options.resolvedHashcatPath), options.hexCharset);
        if (lines.tooLong) {
            return fail(ValidationError::MaskTooLong,
                        tr("The mask file contains a line with more than %1 positions.")
                            .arg(MaskLibrary::MaxMaskPositions),
                        -1, preset.mask);
        }
        if (options.validateIncrement && preset.increment) {
            const bool fits = std::ranges::any_of(lines.positionCounts, [&preset](int count) {
                return incrementLengths(preset.incrementMin, preset.incrementMax, count).valid;
            });
            if (!fits) {
                return fail(ValidationError::InvalidIncrementRange,
                            tr("The increment range does not fit any mask in the mask file."));
            }
        }
        return result;
    }

    // Token Mask reads mask literals byte by byte even under --hex-charset;
    // hex pairing applies only to its charset values.
    const bool maskHexCharset = options.mode != AttackMode::TokenMask && options.hexCharset;
    const MaskCheck mask =
        checkMaskSyntax(preset.mask, preset.charsets, maskHexCharset, options.allowMarkers);
    if (mask.error != ValidationError::None) {
        const bool hasCustomValue = mask.charsetIndex >= 0
                                    && std::cmp_less(mask.charsetIndex, preset.charsets.size())
                                    && !preset.charsets.at(mask.charsetIndex).isEmpty();
        return fail(mask.error, mask.message, mask.charsetIndex,
                    hasCustomValue ? preset.charsets.at(mask.charsetIndex) : preset.mask);
    }
    if (!mask.positions) {
        return result;
    }

    QSet<int> referencedSlots;
    if (options.mode == AttackMode::TokenMask && mask.positions) {
        for (const MaskLibrary::Pattern::Position &position : std::as_const(*mask.positions)) {
            if (position.kind == MaskLibrary::Pattern::Position::Kind::Custom) {
                const int index = position.token.digitValue() - 1;
                if (index >= 0 && index < static_cast<int>(preset.charsets.size())) {
                    referencedSlots.insert(index);
                }
            }
        }
    }
    ValidationResult charsets =
        validateCharsets(preset.charsets, options,
                         options.mode == AttackMode::TokenMask ? &referencedSlots : nullptr);
    if (!charsets.ok()) {
        return charsets;
    }

    if (options.validateIncrement && preset.increment) {
        const int count = static_cast<int>(mask.positions->size());
        const QString incrementError =
            validateIncrementRange(true, preset.incrementMin, preset.incrementMax, count);
        if (!incrementError.isEmpty()) {
            return fail(ValidationError::InvalidIncrementRange, incrementError);
        }
    }

    return result;
}

QString MaskLibrary::validateIncrementRange(bool increment, int incrementMin, int incrementMax,
                                            int positionCount)
{
    if (!increment) {
        return {};
    }
    if (incrementMin != 0 && incrementMax != 0 && incrementMin > incrementMax) {
        return tr("The increment minimum is larger than the maximum.");
    }
    if (positionCount >= 0 && !incrementLengths(incrementMin, incrementMax, positionCount).valid) {
        return tr("The increment range does not fit the mask length.");
    }
    return {};
}

MaskLibrary::IncrementLengths MaskLibrary::incrementLengths(int incrementMin, int incrementMax,
                                                            int positionCount)
{
    IncrementLengths lengths;
    lengths.min = incrementMin == 0 ? 1 : incrementMin;
    lengths.max = incrementMax == 0 ? positionCount : incrementMax;
    // hashcat only clamps the max down to the mask length; a larger min stays
    // and leaves no length to enumerate.
    lengths.max = std::min(lengths.max, positionCount);
    lengths.valid = lengths.min <= lengths.max;
    return lengths;
}

std::optional<QSet<int>> MaskLibrary::expandedCharsetBytes(const std::array<QString, 8> &charsets,
                                                           int index, bool hexCharset,
                                                           const QString &resolvedHashcatPath,
                                                           QString *error, CharsetError *errorKind)
{
    const auto setError = [error, errorKind](CharsetError kind, const QString &text) {
        if (error) {
            *error = text;
        }
        if (errorKind) {
            *errorKind = kind;
        }
    };
    setError(CharsetError::None, QString());

    if (index < 0 || static_cast<std::size_t>(index) >= charsets.size()) {
        setError(CharsetError::InvalidToken, tr("The charset slot does not exist."));
        return std::nullopt;
    }

    struct Slot {
        QSet<int> bytes;
        CharsetError error = CharsetError::None;
        bool isFile = false;
    };

    // hashcat fills the custom charsets in order 1..8, so a reference only
    // sees the slots before it (or the prefix it has built itself).
    QVector<Slot> slotResults(index + 1);
    for (int slot = 0; slot <= index; ++slot) {
        Slot result;
        const QString &value = charsets.at(slot);

        // Without a program path a relative value would be tested against the
        // process cwd, which is not where hashcat runs; treat it as text then.
        if (ProgramPath::existingForHashcat(value, resolvedHashcatPath)) {
            // A charset file's bytes are hashcat's to read; the GUI does not
            // parse the file.
            result.isFile = true;
            slotResults[slot] = result;
            continue;
        }

        const QByteArray text = value.toUtf8();
        for (qsizetype pos = 0; pos < text.size();) {
            const char c = text.at(pos);
            if (c == '?') {
                if (pos + 1 >= text.size()) {
                    result.error = CharsetError::InvalidToken;
                    break;
                }
                const QChar next = QLatin1Char(text.at(pos + 1));
                pos += 2;
                if (next == QLatin1Char('?')) {
                    result.bytes.insert(int('?'));
                    continue;
                }
                if (isCustomToken(next)) {
                    const int referenced = next.digitValue() - 1;
                    if (referenced > slot) {
                        result.error = CharsetError::UndefinedCharset;
                        break;
                    }
                    if (referenced == slot) {
                        // A self reference copies the bytes built so far. A
                        // file-valued slot already has bytes, just unknown ones.
                        if (result.bytes.isEmpty() && !result.isFile) {
                            result.error = CharsetError::UndefinedCharset;
                            break;
                        }
                        continue;
                    }
                    const Slot &earlier = slotResults.at(referenced);
                    if (earlier.isFile) {
                        // Keep parsing: a later invalid token is still an
                        // error hashcat would report after reading the file.
                        result.isFile = true;
                        continue;
                    }
                    if (earlier.error != CharsetError::None) {
                        result.error = earlier.error;
                        break;
                    }
                    if (earlier.bytes.isEmpty()) {
                        result.error = CharsetError::UndefinedCharset;
                        break;
                    }
                    result.bytes.unite(earlier.bytes);
                    continue;
                }
                if (isBuiltinToken(next)) {
                    result.bytes.unite(builtinTokenBytes(next));
                    continue;
                }
                result.error = CharsetError::InvalidToken;
                break;
            }

            if (hexCharset) {
                if (pos + 1 >= text.size()) {
                    result.error = CharsetError::InvalidHex;
                    break;
                }
                const int high = hexDigitValue(QLatin1Char(text.at(pos)));
                const int low = hexDigitValue(QLatin1Char(text.at(pos + 1)));
                if (high < 0 || low < 0) {
                    result.error = CharsetError::InvalidHex;
                    break;
                }
                result.bytes.insert((high * 16) + low);
                pos += 2;
                continue;
            }

            result.bytes.insert(static_cast<unsigned char>(c));
            ++pos;
        }
        slotResults[slot] = result;
    }

    const Slot &result = slotResults.at(index);
    if (result.error != CharsetError::None) {
        switch (result.error) {
        case CharsetError::InvalidToken:
            setError(result.error, tr("Charset %1 holds an invalid mask token.").arg(index + 1));
            break;
        case CharsetError::UndefinedCharset:
            setError(
                result.error,
                tr("Custom charset %1 is empty or references a later charset.").arg(index + 1));
            break;
        case CharsetError::InvalidHex:
            setError(result.error,
                     tr("With --hex-charset, literal text in charset %1 needs pairs of "
                        "hexadecimal digits.")
                         .arg(index + 1));
            break;
        default:
            setError(result.error, QString());
            break;
        }
        return std::nullopt;
    }
    if (result.isFile) {
        setError(CharsetError::FileValue, QString());
        return std::nullopt;
    }
    return result.bytes;
}

MaskLibrary::ValidationResult MaskLibrary::validateCharsets(const std::array<QString, 8> &charsets,
                                                            const ValidationOptions &options,
                                                            const QSet<int> *referencedSlots)
{
    ValidationResult result;
    if (options.mode == AttackMode::TokenMask) {
        // Token Mask resolves only the slots the mask reaches.
        std::array<QList<int>, 8> references;
        std::array<bool, 8> inlineSlot{};
        std::array<bool, 8> active{};
        if (referencedSlots == nullptr) {
            active.fill(true);
        } else {
            const auto markReachable = [&](auto &&self, int slot) -> void {
                if (slot < 0 || slot >= static_cast<int>(charsets.size()) || active.at(slot)) {
                    return;
                }
                active.at(slot) = true;
                const QString &value = charsets.at(slot);
                if (value.isEmpty() || pathState(value, options.resolvedHashcatPath).exists) {
                    return;
                }
                QList<int> refs;
                if (scanTokenMaskCharset(value, options.hexCharset, &refs)
                    != TokenMaskCharsetShape::Valid) {
                    return;
                }
                for (const int referenced : std::as_const(refs)) {
                    self(self, referenced);
                }
            };
            for (const int slot : *referencedSlots) {
                markReachable(markReachable, slot);
            }
        }

        for (int i = 0; std::cmp_less(i, charsets.size()); ++i) {
            if (!active.at(i)) {
                continue;
            }
            const QString &value = charsets.at(i);
            if (value.isEmpty()) {
                continue;
            }
            const PathState path = pathState(value, options.resolvedHashcatPath);
            if (path.exists) {
                if (!path.regularFile || !path.readable) {
                    result.error = ValidationError::InvalidCharsetFile;
                    result.charsetIndex = i;
                    result.offendingValue = value;
                    result.message = tr("Charset %1 names a folder or an unreadable file: %2")
                                         .arg(QString::number(i + 1), value);
                    return result;
                }
                continue;
            }
            inlineSlot.at(i) = true;
            const TokenMaskCharsetShape shape =
                scanTokenMaskCharset(value, options.hexCharset, &references.at(i));
            if (shape != TokenMaskCharsetShape::Valid) {
                result.error = ValidationError::InvalidCharset;
                result.charsetIndex = i;
                result.offendingValue = value;
                result.message =
                    shape == TokenMaskCharsetShape::InvalidToken
                        ? tr("Charset %1 holds an invalid mask token.").arg(i + 1)
                        : tr("With --hex-charset, literal text in charset %1 needs pairs of "
                             "hexadecimal digits.")
                              .arg(i + 1);
                return result;
            }
        }

        enum class RefStatus : std::uint8_t {
            Ok,
            Undefined,
            Cycle,
        };
        std::array<int, 8> state{}; // 0 unvisited, 1 visiting, 2 resolved
        const auto checkSlot = [&](auto &&self, int slot) -> RefStatus {
            if (state.at(slot) == 1) {
                return RefStatus::Cycle;
            }
            if (state.at(slot) == 2) {
                return RefStatus::Ok;
            }
            if (charsets.at(slot).isEmpty()) {
                return RefStatus::Undefined;
            }
            if (!inlineSlot.at(slot)) {
                // A charset file is defined even though its tokens are
                // hashcat's to read.
                state.at(slot) = 2;
                return RefStatus::Ok;
            }
            state.at(slot) = 1;
            for (const int referenced : std::as_const(references.at(slot))) {
                const RefStatus status = self(self, referenced);
                if (status != RefStatus::Ok) {
                    return status;
                }
            }
            state.at(slot) = 2;
            return RefStatus::Ok;
        };

        for (int i = 0; std::cmp_less(i, charsets.size()); ++i) {
            if (!active.at(i) || !inlineSlot.at(i)) {
                continue;
            }
            const RefStatus status = checkSlot(checkSlot, i);
            if (status != RefStatus::Ok) {
                result.error = ValidationError::InvalidCharset;
                result.charsetIndex = i;
                result.offendingValue = charsets.at(i);
                result.message =
                    status == RefStatus::Undefined
                        ? tr("Charset %1 references an empty or undefined charset.").arg(i + 1)
                        : tr("Charset %1 references itself or forms a cycle of charset "
                             "references.")
                              .arg(i + 1);
                return result;
            }
        }
        return result;
    }

    for (int i = 0; std::cmp_less(i, charsets.size()); ++i) {
        const QString &value = charsets.at(i);
        if (value.isEmpty()) {
            continue;
        }
        const PathState path = pathState(value, options.resolvedHashcatPath);
        if (path.exists) {
            if (!path.regularFile || !path.readable) {
                result.error = ValidationError::InvalidCharsetFile;
                result.charsetIndex = i;
                result.offendingValue = value;
                result.message = tr("Charset %1 names a folder or an unreadable file: %2")
                                     .arg(QString::number(i + 1), value);
                return result;
            }
            if (path.size == 0) {
                result.error = ValidationError::InvalidCharsetFile;
                result.charsetIndex = i;
                result.offendingValue = value;
                result.message =
                    tr("Charset %1 names an empty file: %2").arg(QString::number(i + 1), value);
                return result;
            }
            if (path.size > MaxCharsetFileBytes) {
                result.error = ValidationError::InvalidCharsetFile;
                result.charsetIndex = i;
                result.offendingValue = value;
                result.message =
                    tr("Charset %1 names a file larger than hashcat reads (at most %2 bytes): %3")
                        .arg(QString::number(i + 1), QString::number(MaxCharsetFileBytes), value);
                return result;
            }
            continue;
        }
        QString expansionError;
        CharsetError kind = CharsetError::None;
        expandedCharsetBytes(charsets, i, options.hexCharset, options.resolvedHashcatPath,
                             &expansionError, &kind);
        if (kind != CharsetError::None && kind != CharsetError::FileValue) {
            result.error = ValidationError::InvalidCharset;
            result.charsetIndex = i;
            result.offendingValue = value;
            result.message = expansionError.isEmpty()
                                 ? tr("Charset %1 is not valid.").arg(QString::number(i + 1))
                                 : expansionError;
            return result;
        }
    }
    return result;
}

std::optional<MaskLibrary::Pattern> MaskLibrary::Pattern::parse(const QString &mask, QString *error,
                                                                bool allowMarkers)
{
    const auto fail = [error](const QString &text) -> std::optional<Pattern> {
        if (error) {
            *error = text;
        }
        return std::nullopt;
    };

    if (error) {
        error->clear();
    }

    Pattern pattern;
    QString literal;

    const auto flushLiteral = [&pattern, &literal] {
        if (!literal.isEmpty()) {
            pattern.m_tokens.append({Kind::Literal, literal});
            literal.clear();
        }
    };

    for (qsizetype i = 0; i < mask.size(); ++i) {
        const QChar c = mask.at(i);
        if (c != QLatin1Char('?')) {
            literal += c;
            continue;
        }

        if (i + 1 >= mask.size()) {
            return fail(tr("The mask ends with a single ?. Write ?? for a literal question "
                           "mark."));
        }

        const QChar next = mask.at(++i);
        if (next == QLatin1Char('?')) {
            literal += QLatin1Char('?');
            continue;
        }

        flushLiteral();

        if (isCustomToken(next)) {
            pattern.m_tokens.append({Kind::Custom, QStringLiteral("?") + next});
            continue;
        }
        if (isMarker(next)) {
            if (!allowMarkers) {
                return fail(tr("The %1 marker is only available in the Hybrid (mask + ?w/?q) "
                               "mode.")
                                .arg(QStringLiteral("?") + next));
            }
            pattern.m_tokens.append({Kind::Builtin, QStringLiteral("?") + next});
            continue;
        }
        if (isBuiltinToken(next)) {
            pattern.m_tokens.append({Kind::Builtin, QStringLiteral("?") + next});
            continue;
        }

        return fail(tr("Unknown mask token: ?%1").arg(next));
    }

    flushLiteral();
    return pattern;
}

MaskLibrary::Pattern MaskLibrary::Pattern::fromTokens(const QList<Token> &tokens)
{
    Pattern pattern;
    pattern.m_tokens = tokens;
    return pattern;
}

std::optional<QList<MaskLibrary::Pattern::Position>>
MaskLibrary::Pattern::positions(bool hexCharset, QString *error) const
{
    if (error) {
        error->clear();
    }

    QList<Position> result;
    for (const Token &token : m_tokens) {
        if (token.kind != Kind::Literal) {
            if (token.text.size() != 2 || token.text.at(0) != QLatin1Char('?')) {
                if (error) {
                    *error = tr("The mask contains an invalid token: %1").arg(token.text);
                }
                return std::nullopt;
            }
            // ?w/?q place words but hold no charset position, so they do not
            // count toward the mask length hashcat holds.
            if (token.kind == Kind::Builtin
                && (token.text == QLatin1String("?w") || token.text == QLatin1String("?q"))) {
                continue;
            }
            result.append(
                {token.kind == Kind::Custom ? Position::Kind::Custom : Position::Kind::Builtin, 0,
                 token.text.at(1)});
            continue;
        }

        if (!hexCharset) {
            // hashcat positions are bytes, so a literal run is one position
            // per UTF-8 byte.
            const QByteArray utf8 = token.text.toUtf8();
            for (const char c : utf8) {
                result.append({Position::Kind::Literal, static_cast<unsigned char>(c), {}});
            }
            continue;
        }

        // Under --hex-charset a literal run is a sequence of byte pairs; an
        // escaped question mark is one complete literal byte.
        for (qsizetype i = 0; i < token.text.size();) {
            if (token.text.at(i) == QLatin1Char('?')) {
                result.append({Position::Kind::Literal, int('?'), {}});
                ++i;
                continue;
            }
            if (i + 1 >= token.text.size()) {
                if (error) {
                    *error = tr("With --hex-charset, literal text needs an even number of "
                                "hexadecimal digits: %1")
                                 .arg(token.text);
                }
                return std::nullopt;
            }
            const int high = hexDigitValue(token.text.at(i));
            const int low = hexDigitValue(token.text.at(i + 1));
            if (high < 0 || low < 0) {
                if (error) {
                    *error = tr("With --hex-charset, literal text must be hexadecimal: %1")
                                 .arg(token.text);
                }
                return std::nullopt;
            }
            result.append({Position::Kind::Literal, (high * 16) + low, {}});
            i += 2;
        }
    }
    return result;
}

const QList<MaskLibrary::Pattern::Token> &MaskLibrary::Pattern::tokens() const
{
    return m_tokens;
}

QString MaskLibrary::Pattern::toString() const
{
    QString mask;
    for (const Token &token : m_tokens) {
        if (token.kind == Kind::Literal) {
            for (const QChar c : token.text) {
                if (c == QLatin1Char('?')) {
                    mask += QLatin1String("??");
                } else {
                    mask += c;
                }
            }
        } else {
            mask += token.text;
        }
    }
    return mask;
}

bool MaskLibrary::Pattern::isEmpty() const
{
    return m_tokens.isEmpty();
}

MaskLibrary::MaskMarkers MaskLibrary::maskMarkers(const QString &mask)
{
    MaskMarkers markers;
    for (qsizetype i = 0; i < mask.size(); ++i) {
        if (mask.at(i) != QLatin1Char('?')) {
            continue;
        }
        if (i + 1 >= mask.size()) {
            break; // a trailing ? stands for itself
        }
        const QChar token = mask.at(++i);
        if (token == QLatin1Char('?')) {
            continue; // the literal pair is consumed
        }
        if (token == QLatin1Char('w')) {
            ++markers.word;
        } else if (token == QLatin1Char('q')) {
            ++markers.second;
            if (markers.word == 0) {
                markers.secondBeforeWord = true;
            }
        }
    }
    return markers;
}

QString MaskLibrary::maskFileFilter()
{
    return tr("Mask files (*.%1);;All files (*)").arg(QString(AppConstants::Files::MaskFileSuffix));
}

QString MaskLibrary::charsetFileFilter(AttackMode mode)
{
    if (mode == AttackMode::TokenMask) {
        return tr("All files (*)");
    }
    return tr("Charset files (*.%1);;All files (*)")
        .arg(QString(AppConstants::Files::CharsetFileSuffix));
}
