/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "maskbuilder.h"
#include "masklibrary.h"
#include "testenvironment.h"

#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QTest>
#include <algorithm>
#include <array>

namespace
{
// The ASCII characters a mask token stands for, through the same engine the
// application uses. Empty means "unknown" (a charset file).
QString tokenCharacters(const QString &token, const std::array<QString, 8> &custom)
{
    QSet<int> bytes;
    if (token.size() == 2 && token.at(0) == QLatin1Char('?') && token.at(1).isDigit()) {
        QString error;
        const std::optional<QSet<int>> expanded = MaskLibrary::expandedCharsetBytes(
            custom, token.at(1).digitValue() - 1, false, QString(), &error);
        if (!expanded) {
            return {};
        }
        bytes = *expanded;
    } else if (token.size() == 2 && token.at(0) == QLatin1Char('?')) {
        std::array<QString, 8> single{};
        single.at(0) = token;
        QString error;
        const std::optional<QSet<int>> expanded =
            MaskLibrary::expandedCharsetBytes(single, 0, false, QString(), &error);
        if (!expanded) {
            return {};
        }
        bytes = *expanded;
    }
    QString characters;
    for (const int byte : std::as_const(bytes)) {
        if (byte >= 0 && byte < 128) {
            characters.append(QChar(byte));
        }
    }
    return characters;
}

QString scratchFile(const QString &name)
{
    return TestEnvironment::scratchDir().filePath(name);
}

QString maskError(const QString &mask, const std::array<QString, 8> &charsets, bool hexCharset,
                  bool allowMarkers)
{
    MaskLibrary::Preset preset;
    preset.mask = mask;
    preset.charsets = charsets;
    MaskLibrary::ValidationOptions options;
    options.hexCharset = hexCharset;
    options.allowMaskFile = false;
    options.allowMarkers = allowMarkers;
    options.validateIncrement = false;
    return MaskLibrary::validatePreset(preset, options).message;
}
} // namespace

// The UI independent mask model: the one charset reference, the templates
// and the position parser/formatter.
class TestMaskLibrary : public QObject
{
    Q_OBJECT

private slots:
    void builtinCharsetsAreTheOneReference();
    void builtinByteSetsMatchTheDisplayedCharacters();
    void everyTemplateParsesAndUsesDefinedCharsets();
    void everyTemplateExampleMatchesItsMask();
    void patternRoundTrips();
    void patternEscapesLiteralQuestionMarks();
    void patternReportsUnknownTokens();
    void patternKnowsTheWordMarkers();
    void positionsSplitMaskTokens();
    void validateNamesEmptyCustomCharsets();
    void validateChecksHexLiterals();
    void validateRefusesMoreThan256Positions();
    void fileFiltersFollowTheMode();
    void expansionFollowsHashcat();
    void expansionUnderHexCharset();
    void expansionHandlesFiles();
    void expansionKeepsCheckingAfterAFile();
    void validateCharsetExpansionsRefusesNonFiles();
    void incrementRangeKnowsTheMaskLength();
    void validatePresetUsesSharedFileSemantics();
    void validateTokenMaskHexCharsets();
    void validateTokenMaskCharsets();
    void validatePresetRejectsTemplateMaskPaths();
    void builderStateTracksTokensDirtyAndValidation();
    void builderStateSplitsLiteralsAndMovesTokens();
    void builderStateFailureIsAtomic();
    void tokenMaskIncrementCountsTokenPositions();
};

void TestMaskLibrary::builtinCharsetsAreTheOneReference()
{
    const QString reference = MaskLibrary::charsetReference();
    QSet<QString> tokens;
    for (const MaskLibrary::Charset &charset : MaskLibrary::builtinCharsets()) {
        QVERIFY2(reference.contains(charset.token), qPrintable(charset.token));
        QVERIFY(!tokens.contains(charset.token));
        tokens.insert(charset.token);
    }

    // The literal pair is part of the same table, not a tooltip-only text.
    QVERIFY(tokens.contains(QStringLiteral("??")));
    // Its explanation comes from the table's range, not a special case.
    QVERIFY(reference.contains(QStringLiteral("literal question mark")));
    for (const QString &token :
         {QStringLiteral("?l"), QStringLiteral("?u"), QStringLiteral("?d"), QStringLiteral("?h"),
          QStringLiteral("?H"), QStringLiteral("?s"), QStringLiteral("?a"), QStringLiteral("?b")}) {
        QVERIFY2(tokens.contains(token), qPrintable(token));
    }
}

// The explicit byte model is the data; the display text is a label. At least
// the rows whose display text lists their characters have to agree.
void TestMaskLibrary::builtinByteSetsMatchTheDisplayedCharacters()
{
    const auto expand = [](const QString &token) -> QSet<int> {
        std::array<QString, 8> charsets{};
        charsets.at(0) = token;
        QString error;
        const std::optional<QSet<int>> expanded =
            MaskLibrary::expandedCharsetBytes(charsets, 0, false, QString(), &error);
        if (!expanded) {
            return {};
        }
        return *expanded;
    };

    for (const MaskLibrary::Charset &charset : MaskLibrary::builtinCharsets()) {
        if (charset.token == QLatin1String("?a") || charset.token == QLatin1String("?b")
            || charset.token == QLatin1String("??")) {
            continue;
        }
        QSet<int> expected;
        for (const QChar c : charset.characters) {
            expected.insert(c.unicode());
        }
        QVERIFY2(expand(charset.token) == expected, qPrintable(charset.token));
    }

    // ?a and ?b display labels, not enumerations, so pin their byte models
    // directly: every printable byte, and every byte value.
    QSet<int> printable;
    for (int byte = 0x20; byte <= 0x7e; ++byte) {
        printable.insert(byte);
    }
    QCOMPARE(expand(QStringLiteral("?a")), printable);
    QSet<int> everyByte;
    for (int byte = 0; byte < 256; ++byte) {
        everyByte.insert(byte);
    }
    QCOMPARE(expand(QStringLiteral("?b")), everyByte);
}

void TestMaskLibrary::everyTemplateParsesAndUsesDefinedCharsets()
{
    const QList<MaskLibrary::Template> &templates = MaskLibrary::templates();
    QVERIFY(!templates.isEmpty());

    for (const MaskLibrary::Template &entry : templates) {
        // Hashcat positions are bytes; a non-ASCII template would promise
        // candidates (per character) the mask cannot produce (per byte).
        const auto isAscii = [](const QString &text) {
            return std::ranges::all_of(text, [](QChar c) { return c.unicode() < 128; });
        };
        QVERIFY2(isAscii(entry.mask) && isAscii(entry.example), qPrintable(entry.mask));
        for (const QString &charset : entry.charsets) {
            QVERIFY2(isAscii(charset), qPrintable(entry.title));
        }

        QString error;
        const std::optional<MaskLibrary::Pattern> pattern =
            MaskLibrary::Pattern::parse(entry.mask, &error);
        if (!pattern) {
            QFAIL(qPrintable(entry.mask + QStringLiteral(": ") + error));
        }
        QCOMPARE(pattern->toString(), entry.mask);

        // A template's custom markers have to be filled by the template.
        for (const MaskLibrary::Pattern::Token &token : pattern->tokens()) {
            if (token.kind != MaskLibrary::Pattern::Kind::Custom) {
                continue;
            }
            const int index = token.text.at(1).digitValue() - 1;
            QVERIFY2(index >= 0 && index < 8, qPrintable(token.text));
            QVERIFY2(!entry.charsets.at(index).isEmpty(), qPrintable(token.text));
        }

        // A template that sets increment bounds names a real range.
        if (entry.increment) {
            QVERIFY(entry.incrementMin > 0);
            QVERIFY(entry.incrementMax >= entry.incrementMin);
        }

        QVERIFY2(!maskError(entry.mask, entry.charsets, false, false).size(),
                 qPrintable(entry.mask));
    }
}

void TestMaskLibrary::everyTemplateExampleMatchesItsMask()
{
    for (const MaskLibrary::Template &entry : MaskLibrary::templates()) {
        QVERIFY2(!entry.example.isEmpty(), qPrintable(entry.mask));
        QString error;
        const std::optional<MaskLibrary::Pattern> pattern =
            MaskLibrary::Pattern::parse(entry.mask, &error);
        if (!pattern) {
            QFAIL(qPrintable(entry.mask + QStringLiteral(": ") + error));
        }

        QString remaining = entry.example;
        for (const MaskLibrary::Pattern::Token &token : pattern->tokens()) {
            if (token.kind == MaskLibrary::Pattern::Kind::Literal) {
                QVERIFY2(remaining.startsWith(token.text), qPrintable(entry.example));
                remaining.remove(0, token.text.size());
                continue;
            }
            QVERIFY2(!remaining.isEmpty(), qPrintable(entry.example));
            const QChar c = remaining.at(0);
            remaining.remove(0, 1);
            const QString characters = tokenCharacters(token.text, entry.charsets);
            if (!characters.isEmpty()) {
                QVERIFY2(characters.contains(c),
                         qPrintable(QStringLiteral("%1: %2 does not fit %3")
                                        .arg(entry.mask, QString(c), token.text)));
            }
        }
        QVERIFY2(remaining.isEmpty(), qPrintable(entry.example));

        // An incrementing template's example is a length the run can reach.
        if (entry.increment) {
            QVERIFY(entry.example.size() >= entry.incrementMin);
            QVERIFY(entry.example.size() <= entry.incrementMax);
        }
    }
}

void TestMaskLibrary::patternRoundTrips()
{
    const QString mask = QStringLiteral("?l?dabc?1");
    QString error;
    const std::optional<MaskLibrary::Pattern> pattern = MaskLibrary::Pattern::parse(mask, &error);
    if (!pattern) {
        QFAIL(qPrintable(error));
    }
    QCOMPARE(pattern->toString(), mask);

    const QList<MaskLibrary::Pattern::Token> &tokens = pattern->tokens();
    QCOMPARE(tokens.size(), 4);
    QCOMPARE(tokens.at(0).kind, MaskLibrary::Pattern::Kind::Builtin);
    QCOMPARE(tokens.at(1).kind, MaskLibrary::Pattern::Kind::Builtin);
    QCOMPARE(tokens.at(2).kind, MaskLibrary::Pattern::Kind::Literal);
    QCOMPARE(tokens.at(2).text, QStringLiteral("abc"));
    QCOMPARE(tokens.at(3).kind, MaskLibrary::Pattern::Kind::Custom);

    const std::optional<MaskLibrary::Pattern> empty =
        MaskLibrary::Pattern::parse(QString(), &error);
    if (!empty) {
        QFAIL(qPrintable(error));
    }
    QVERIFY(empty->isEmpty());
}

void TestMaskLibrary::patternEscapesLiteralQuestionMarks()
{
    QString error;
    const std::optional<MaskLibrary::Pattern> pattern =
        MaskLibrary::Pattern::parse(QStringLiteral("a??b?d"), &error);
    if (!pattern) {
        QFAIL(qPrintable(error));
    }
    // The literal run holds the unescaped question mark, the mask the pair.
    QCOMPARE(pattern->tokens().at(0).text, QStringLiteral("a?b"));
    QCOMPARE(pattern->toString(), QStringLiteral("a??b?d"));

    // A single trailing ? is an error, not a literal.
    QVERIFY(!MaskLibrary::Pattern::parse(QStringLiteral("?d?"), &error).has_value());
    QVERIFY(!error.isEmpty());
}

void TestMaskLibrary::patternReportsUnknownTokens()
{
    QString error;
    QVERIFY(!MaskLibrary::Pattern::parse(QStringLiteral("?x"), &error).has_value());
    QVERIFY(!error.isEmpty());
    // Only ?1 through ?8 are custom references.
    QVERIFY(!MaskLibrary::Pattern::parse(QStringLiteral("?0"), &error).has_value());
    QVERIFY(!error.isEmpty());
    QVERIFY(!MaskLibrary::Pattern::parse(QStringLiteral("?9"), &error).has_value());
    QVERIFY(!error.isEmpty());
}

void TestMaskLibrary::patternKnowsTheWordMarkers()
{
    QString error;
    QVERIFY(!MaskLibrary::Pattern::parse(QStringLiteral("?w"), &error).has_value());
    QVERIFY(!MaskLibrary::Pattern::parse(QStringLiteral("?q"), &error).has_value());

    // Hybrid mode 12 is the one place they are part of a mask.
    const std::optional<MaskLibrary::Pattern> pattern =
        MaskLibrary::Pattern::parse(QStringLiteral("?d?w"), &error, /*allowMarkers=*/true);
    if (!pattern) {
        QFAIL(qPrintable(error));
    }
    QCOMPARE(pattern->tokens().at(1).text, QStringLiteral("?w"));
    // A marker places a word but holds no charset position.
    const auto positions = pattern->positions(false, &error);
    if (!positions) {
        QFAIL(qPrintable(error));
    }
    QCOMPARE(positions->size(), 1);
    const std::optional<MaskLibrary::Pattern> both =
        MaskLibrary::Pattern::parse(QStringLiteral("?w?d?q"), &error, /*allowMarkers=*/true);
    if (!both) {
        QFAIL(qPrintable(error));
    }
    const auto bothPositions = both->positions(false, &error);
    if (!bothPositions) {
        QFAIL(qPrintable(error));
    }
    QCOMPARE(bothPositions->size(), 1);
}

void TestMaskLibrary::positionsSplitMaskTokens()
{
    QString error;
    const std::optional<MaskLibrary::Pattern> pattern =
        MaskLibrary::Pattern::parse(QStringLiteral("?l?dabc?1"), &error);
    if (!pattern) {
        QFAIL(qPrintable(error));
    }
    const std::optional<QList<MaskLibrary::Pattern::Position>> positions =
        pattern->positions(false, &error);
    if (!positions) {
        QFAIL(qPrintable(error));
    }
    // ?l ?d a b c ?1: a literal run is one position per byte.
    QCOMPARE(positions->size(), 6);
    QCOMPARE(positions->at(0).kind, MaskLibrary::Pattern::Position::Kind::Builtin);
    QCOMPARE(positions->at(0).token, QLatin1Char('l'));
    QCOMPARE(positions->at(2).kind, MaskLibrary::Pattern::Position::Kind::Literal);
    QCOMPARE(positions->at(2).byte, int('a'));
    QCOMPARE(positions->at(4).byte, int('c'));
    QCOMPARE(positions->at(5).kind, MaskLibrary::Pattern::Position::Kind::Custom);
    QCOMPARE(positions->at(5).token, QLatin1Char('1'));

    // Under --hex-charset a literal run is byte pairs, and ?? is one byte.
    const std::optional<MaskLibrary::Pattern> hex =
        MaskLibrary::Pattern::parse(QStringLiteral("41?d??"), &error);
    if (!hex) {
        QFAIL(qPrintable(error));
    }
    const std::optional<QList<MaskLibrary::Pattern::Position>> hexPositions =
        hex->positions(true, &error);
    if (!hexPositions) {
        QFAIL(qPrintable(error));
    }
    QCOMPARE(hexPositions->size(), 3);
    QCOMPARE(hexPositions->at(0).byte, 0x41);
    QCOMPARE(hexPositions->at(1).kind, MaskLibrary::Pattern::Position::Kind::Builtin);
    QCOMPARE(hexPositions->at(2).byte, int('?'));

    const std::optional<MaskLibrary::Pattern> odd =
        MaskLibrary::Pattern::parse(QStringLiteral("414"), &error);
    if (!odd) {
        QFAIL(qPrintable(error));
    }
    QVERIFY(!odd->positions(true, &error).has_value());
    QVERIFY(!error.isEmpty());
}

void TestMaskLibrary::validateNamesEmptyCustomCharsets()
{
    std::array<QString, 8> charsets;
    QVERIFY(maskError(QStringLiteral("?d?d"), charsets, false, false).isEmpty());

    // ?1 is referenced but its row is empty.
    QVERIFY(!maskError(QStringLiteral("?1?d"), charsets, false, false).isEmpty());

    charsets.at(0) = QStringLiteral("abc");
    QVERIFY(maskError(QStringLiteral("?1?d"), charsets, false, false).isEmpty());

    // An undefined higher slot is reported the same way.
    QVERIFY(!maskError(QStringLiteral("?8"), charsets, false, false).isEmpty());
}

void TestMaskLibrary::validateChecksHexLiterals()
{
    const std::array<QString, 8> charsets;
    QVERIFY(maskError(QStringLiteral("?d4142"), charsets, true, false).isEmpty());
    // An odd number of hex digits or a non-hex literal cannot be a byte pair.
    QVERIFY(!maskError(QStringLiteral("?d414"), charsets, true, false).isEmpty());
    QVERIFY(!maskError(QStringLiteral("?dzz"), charsets, true, false).isEmpty());
    // Without the flag the same text is ordinary literal text.
    QVERIFY(maskError(QStringLiteral("?dzz"), charsets, false, false).isEmpty());

    // ?? stays a literal question-mark byte next to hex digits.
    QVERIFY(maskError(QStringLiteral("?d??41"), charsets, true, false).isEmpty());
    QVERIFY(maskError(QStringLiteral("41??42"), charsets, true, false).isEmpty());
    QVERIFY(!maskError(QStringLiteral("?d??4"), charsets, true, false).isEmpty());
    QVERIFY(!maskError(QStringLiteral("?d4??1"), charsets, true, false).isEmpty());
}

void TestMaskLibrary::validateRefusesMoreThan256Positions()
{
    const std::array<QString, 8> charsets;
    const QString longest = QStringLiteral("?d").repeated(MaskLibrary::MaxMaskPositions);
    QVERIFY(maskError(longest, charsets, false, false).isEmpty());
    QVERIFY(!maskError(longest + QStringLiteral("?d"), charsets, false, false).isEmpty());
    // Markers added to a full Hybrid mask do not push it past the limit.
    QVERIFY(maskError(longest + QStringLiteral("?w?q"), charsets, false, true).isEmpty());
    QVERIFY(!maskError(longest + QStringLiteral("?d?w"), charsets, false, true).isEmpty());
}

void TestMaskLibrary::fileFiltersFollowTheMode()
{
    QVERIFY(MaskLibrary::maskFileFilter().contains(QStringLiteral("*.hcmask")));
    QVERIFY(
        MaskLibrary::charsetFileFilter(AttackMode::BruteForce).contains(QStringLiteral("*.hcchr")));
    // Token Mask reads arbitrary line-per-token lists.
    QVERIFY(
        !MaskLibrary::charsetFileFilter(AttackMode::TokenMask).contains(QStringLiteral("*.hcchr")));
}

void TestMaskLibrary::expansionFollowsHashcat()
{
    std::array<QString, 8> charsets;
    QString error;
    MaskLibrary::CharsetError kind = MaskLibrary::CharsetError::None;
    const auto expand = [&](int index) {
        return MaskLibrary::expandedCharsetBytes(charsets, index, false, QString(), &error, &kind);
    };

    charsets.at(0) = QStringLiteral("a?d");
    std::optional<QSet<int>> bytes = expand(0);
    if (!bytes) {
        QFAIL(qPrintable(error));
    }
    QCOMPARE(kind, MaskLibrary::CharsetError::None);
    QCOMPARE(bytes->size(), 11);
    QVERIFY(bytes->contains('a'));
    for (int digit = 0; digit <= 9; ++digit) {
        QVERIFY(bytes->contains('0' + digit));
    }

    charsets.at(0) = QStringLiteral("??");
    bytes = expand(0);
    if (!bytes) {
        QFAIL(qPrintable(error));
    }
    QVERIFY(*bytes == QSet<int>{'?'});

    // A self reference copies the bytes built so far, none is undefined.
    charsets.at(0) = QStringLiteral("ab?1");
    bytes = expand(0);
    if (!bytes) {
        QFAIL(qPrintable(error));
    }
    QVERIFY(*bytes == (QSet<int>{'a', 'b'}));
    charsets.at(0) = QStringLiteral("?1a");
    QVERIFY(!expand(0).has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::UndefinedCharset);

    charsets.at(0) = QStringLiteral("ab");
    charsets.at(1) = QStringLiteral("?1");
    bytes = expand(1);
    if (!bytes) {
        QFAIL(qPrintable(error));
    }
    QVERIFY(*bytes == (QSet<int>{'a', 'b'}));

    // A later slot has not been filled when the reference is read.
    charsets.at(1) = QStringLiteral("?3");
    QVERIFY(!expand(1).has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::UndefinedCharset);

    charsets.at(1) = QStringLiteral("?x");
    QVERIFY(!expand(1).has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::InvalidToken);
    charsets.at(1) = QStringLiteral("a?");
    QVERIFY(!expand(1).has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::InvalidToken);

    // Only ?1 through ?8 are custom references; ?0 and ?9 are no tokens.
    charsets.at(1) = QStringLiteral("?9");
    QVERIFY(!expand(1).has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::InvalidToken);
    charsets.at(1) = QStringLiteral("?0");
    QVERIFY(!expand(1).has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::InvalidToken);

    // Literal characters are UTF-8 bytes.
    charsets.at(1) = QStringLiteral("ä");
    bytes = expand(1);
    if (!bytes) {
        QFAIL(qPrintable(error));
    }
    QVERIFY(*bytes == (QSet<int>{0xc3, 0xa4}));
}

void TestMaskLibrary::expansionUnderHexCharset()
{
    std::array<QString, 8> charsets;
    QString error;
    MaskLibrary::CharsetError kind = MaskLibrary::CharsetError::None;
    const auto expand = [&](int index) {
        return MaskLibrary::expandedCharsetBytes(charsets, index, true, QString(), &error, &kind);
    };

    charsets.at(0) = QStringLiteral("4142");
    std::optional<QSet<int>> bytes = expand(0);
    if (!bytes) {
        QFAIL(qPrintable(error));
    }
    QVERIFY(*bytes == (QSet<int>{0x41, 0x42}));

    // Tokens keep their meaning next to hex literals.
    charsets.at(0) = QStringLiteral("?d41");
    bytes = expand(0);
    if (!bytes) {
        QFAIL(qPrintable(error));
    }
    QCOMPARE(bytes->size(), 11);
    QVERIFY(bytes->contains(0x41));

    charsets.at(0) = QStringLiteral("414");
    QVERIFY(!expand(0).has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::InvalidHex);
    charsets.at(0) = QStringLiteral("zz");
    QVERIFY(!expand(0).has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::InvalidHex);

    charsets.at(0) = QStringLiteral("??");
    bytes = expand(0);
    if (!bytes) {
        QFAIL(qPrintable(error));
    }
    QVERIFY(*bytes == QSet<int>{'?'});
}

void TestMaskLibrary::expansionHandlesFiles()
{
    const QString file = scratchFile(QStringLiteral("engine-charset.hcchr"));
    QVERIFY(TestEnvironment::writeFile(file, QByteArrayLiteral("abc")));

    std::array<QString, 8> charsets;
    charsets.at(0) = file;
    QString error;
    MaskLibrary::CharsetError kind = MaskLibrary::CharsetError::None;
    QVERIFY(!MaskLibrary::expandedCharsetBytes(charsets, 0, false, QString(), &error, &kind)
                 .has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::FileValue);

    // A slot depending on a file is unknown too.
    charsets.at(1) = QStringLiteral("?1");
    QVERIFY(!MaskLibrary::expandedCharsetBytes(charsets, 1, false, QString(), &error, &kind)
                 .has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::FileValue);
}

void TestMaskLibrary::expansionKeepsCheckingAfterAFile()
{
    const QString file = scratchFile(QStringLiteral("engine-file-then-error.hcchr"));
    QVERIFY(TestEnvironment::writeFile(file, QByteArrayLiteral("abc")));

    std::array<QString, 8> charsets;
    charsets.at(0) = file;
    // A reference to a file does not make the rest of the value valid.
    charsets.at(1) = QStringLiteral("?1?x");
    QString error;
    MaskLibrary::CharsetError kind = MaskLibrary::CharsetError::None;
    QVERIFY(!MaskLibrary::expandedCharsetBytes(charsets, 1, false, QString(), &error, &kind)
                 .has_value());
    QCOMPARE(kind, MaskLibrary::CharsetError::InvalidToken);
}

void TestMaskLibrary::validateCharsetExpansionsRefusesNonFiles()
{
    std::array<QString, 8> charsets;
    const MaskLibrary::ValidationOptions options = MaskLibrary::validationOptions(
        AttackMode::BruteForce, false, QString(), /*literalMaskOnly=*/true);
    // Inline text is fine.
    charsets.at(0) = QStringLiteral("abc");
    QVERIFY(MaskLibrary::validateCharsets(charsets, options).ok());

    // A folder is not a charset file hashcat could read.
    charsets.at(0) = TestEnvironment::scratchDir().path();
    QVERIFY(!MaskLibrary::validateCharsets(charsets, options).ok());

    // An existing readable file is left to hashcat.
    const QString file = scratchFile(QStringLiteral("valid-charset.hcchr"));
    QVERIFY(TestEnvironment::writeFile(file, QByteArrayLiteral("abc")));
    charsets.at(0) = file;
    QVERIFY(MaskLibrary::validateCharsets(charsets, options).ok());
}

void TestMaskLibrary::incrementRangeKnowsTheMaskLength()
{
    // The global rule: min > max, both set, with or without the mask length.
    QVERIFY(!MaskLibrary::validateIncrementRange(true, 5, 3, 4).isEmpty());
    QVERIFY(!MaskLibrary::validateIncrementRange(true, 5, 3).isEmpty());

    // With the mask length, a minimum past it leaves no length at all.
    QVERIFY(!MaskLibrary::validateIncrementRange(true, 5, 8, 4).isEmpty());
    QVERIFY(!MaskLibrary::validateIncrementRange(true, 5, 0, 4).isEmpty());
    // A maximum past the mask is clamped, not an error.
    QVERIFY(MaskLibrary::validateIncrementRange(true, 2, 8, 4).isEmpty());
    // Bounds are ignored while incrementing is off.
    QVERIFY(MaskLibrary::validateIncrementRange(false, 5, 0, 4).isEmpty());
}

void TestMaskLibrary::validatePresetUsesSharedFileSemantics()
{
    MaskLibrary::Preset preset;
    MaskLibrary::ValidationOptions options;
    options.mode = AttackMode::BruteForce;
    options.hexCharset = false;
    options.allowMaskFile = true;
    options.resolvedHashcatPath = QString();

    // Whitespace-only is empty, matching launch validation.
    preset.mask = QStringLiteral("   ");
    MaskLibrary::ValidationResult result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::EmptyMask);

    // Invalid syntax and invalid inline charsets are named.
    preset.mask = QStringLiteral("?x");
    result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidMask);
    preset.mask = QStringLiteral("?1");
    preset.charsets.at(0) = QStringLiteral("?x");
    result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QCOMPARE(result.charsetIndex, 0);

    // A mask file must be readable and regular, and conflicts with charsets.
    const QString maskFile = scratchFile(QStringLiteral("preset-mask.hcmask"));
    QVERIFY(TestEnvironment::writeFile(maskFile, QByteArrayLiteral("?d\n")));
    preset = {};
    preset.mask = maskFile;
    result = MaskLibrary::validatePreset(preset, options);
    QVERIFY(result.ok());
    QVERIFY(result.maskIsFile);

    preset.charsets.at(0) = QStringLiteral("abc");
    result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::MaskFileWithCharset);

    preset = {};
    preset.mask = TestEnvironment::scratchDir().path();
    result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidMaskFile);

    QFile unreadable(maskFile);
    QVERIFY(unreadable.setPermissions(QFileDevice::WriteOwner));
    if (!QFileInfo(maskFile).isReadable()) {
        preset = {};
        preset.mask = maskFile;
        result = MaskLibrary::validatePreset(preset, options);
        QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidMaskFile);
    }
    QVERIFY(unreadable.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner));

    // A charset path must be a readable regular file too.
    preset = {};
    preset.mask = QStringLiteral("?1");
    preset.charsets.at(0) = TestEnvironment::scratchDir().path();
    result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharsetFile);
    QCOMPARE(result.charsetIndex, 0);

    // Empty and oversized charset files fail like hashcat's reader.
    const QString emptyCharset = scratchFile(QStringLiteral("empty-charset.hcchr"));
    const QString maxCharset = scratchFile(QStringLiteral("max-charset.hcchr"));
    const QString largeCharset = scratchFile(QStringLiteral("large-charset.hcchr"));
    QVERIFY(TestEnvironment::writeFile(emptyCharset, QByteArray()));
    QVERIFY(TestEnvironment::writeFile(maxCharset, QByteArray(1022, 'a')));
    QVERIFY(TestEnvironment::writeFile(largeCharset, QByteArray(1023, 'a')));
    preset.charsets.at(0) = emptyCharset;
    result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharsetFile);
    QVERIFY(result.message.contains(QStringLiteral("empty")));
    preset.charsets.at(0) = largeCharset;
    result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharsetFile);
    preset.charsets.at(0) = maxCharset;
    QVERIFY(MaskLibrary::validatePreset(preset, options).ok());

    // Mask-file lines are capped at 256; increment only needs one fitting line.
    const QString incrementMask = scratchFile(QStringLiteral("increment-lines.hcmask"));
    const QString longMask = scratchFile(QStringLiteral("long-line.hcmask"));
    QVERIFY(TestEnvironment::writeFile(incrementMask, QByteArrayLiteral("?d\n?d?d?d\n")));
    QVERIFY(TestEnvironment::writeFile(
        longMask,
        QStringLiteral("?d").repeated(MaskLibrary::MaxMaskPositions + 1).toUtf8() + "\n"));
    preset = {};
    preset.mask = incrementMask;
    preset.increment = true;
    preset.incrementMin = 5;
    result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidIncrementRange);
    preset.incrementMin = 4;
    QCOMPARE(MaskLibrary::validatePreset(preset, options).error,
             MaskLibrary::ValidationError::InvalidIncrementRange);
    preset.incrementMin = 2;
    preset.incrementMax = 3;
    QVERIFY(MaskLibrary::validatePreset(preset, options).ok());
    preset.increment = false;
    preset.mask = longMask;
    QCOMPARE(MaskLibrary::validatePreset(preset, options).error,
             MaskLibrary::ValidationError::MaskTooLong);
}

void TestMaskLibrary::validateTokenMaskHexCharsets()
{
    MaskLibrary::Preset preset;
    preset.mask = QStringLiteral("?1");
    MaskLibrary::ValidationOptions options;
    options.mode = AttackMode::TokenMask;
    options.hexCharset = true;
    options.allowMaskFile = false;
    options.resolvedHashcatPath = QString();

    // Inline charset literals are hex pairs, while ? tokens keep working.
    preset.charsets.at(0) = QStringLiteral("616263");
    QVERIFY(MaskLibrary::validatePreset(preset, options).ok());
    preset.charsets.at(0) = QStringLiteral("?d41");
    QVERIFY(MaskLibrary::validatePreset(preset, options).ok());

    preset.charsets.at(0) = QStringLiteral("abc");
    MaskLibrary::ValidationResult result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QCOMPARE(result.charsetIndex, 0);
    QVERIFY(result.message.contains(QStringLiteral("hexadecimal")));

    preset.charsets.at(0) = QStringLiteral("?x");
    result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QVERIFY(result.message.contains(QStringLiteral("invalid mask token")));

    // The mask itself stays byte-by-byte under --hex-charset.
    preset = {};
    preset.mask = QStringLiteral("Pass?1");
    preset.charsets.at(0) = QStringLiteral("41");
    QVERIFY(MaskLibrary::validatePreset(preset, options).ok());
}

void TestMaskLibrary::validateTokenMaskCharsets()
{
    MaskLibrary::Preset preset;
    preset.mask = QStringLiteral("?1");
    MaskLibrary::ValidationOptions options;
    options.mode = AttackMode::TokenMask;
    options.allowMaskFile = false;
    options.resolvedHashcatPath = QString();
    const auto validate = [&preset, &options]() {
        return MaskLibrary::validatePreset(preset, options);
    };

    // Token Mask charset syntax is checked in both hex and plain modes.
    preset.charsets.at(0) = QStringLiteral("?x");
    MaskLibrary::ValidationResult result = validate();
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QCOMPARE(result.charsetIndex, 0);
    QVERIFY(result.message.contains(QStringLiteral("invalid mask token")));

    preset.charsets.at(0) = QStringLiteral("?");
    result = validate();
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QVERIFY(result.message.contains(QStringLiteral("invalid mask token")));

    // References resolve across slots, including forward references.
    preset.charsets.at(0) = QStringLiteral("?2");
    result = validate();
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QCOMPARE(result.charsetIndex, 0);
    QVERIFY(result.message.contains(QStringLiteral("empty or undefined")));

    preset.charsets.at(0) = QStringLiteral("?1");
    result = validate();
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QVERIFY(result.message.contains(QStringLiteral("references itself")));

    preset.charsets.at(0) = QStringLiteral("?2");
    preset.charsets.at(1) = QStringLiteral("?1");
    result = validate();
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QVERIFY(result.message.contains(QStringLiteral("references itself")));

    preset.charsets.at(0) = QStringLiteral("ab?1");
    preset.charsets.at(1).clear();
    result = validate();
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QVERIFY(result.message.contains(QStringLiteral("references itself")));

    preset.charsets.at(0) = QStringLiteral("?2");
    preset.charsets.at(1) = QStringLiteral("abc");
    QVERIFY(validate().ok());

    // A file-valued slot is defined even when another slot references it.
    const QString file = scratchFile(QStringLiteral("tokenmask-charset.txt"));
    QVERIFY(TestEnvironment::writeFile(file, QByteArrayLiteral("token\n")));
    preset.charsets.at(1) = file;
    QVERIFY(validate().ok());

    // Hex pairing applies to literals; references and cycles still apply.
    options.hexCharset = true;
    preset.charsets.at(0) = QStringLiteral("?2");
    preset.charsets.at(1) = QStringLiteral("616263");
    QVERIFY(validate().ok());
    preset.charsets.at(1) = QStringLiteral("abc");
    result = validate();
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QCOMPARE(result.charsetIndex, 1);
    QVERIFY(result.message.contains(QStringLiteral("hexadecimal")));
    preset.charsets.at(0) = QStringLiteral("?2");
    preset.charsets.at(1) = QStringLiteral("?2");
    result = validate();
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QVERIFY(result.message.contains(QStringLiteral("references itself")));

    // Unreached Token Mask slots may hold invalid tokens or cycles.
    options.hexCharset = false;
    preset = {};
    preset.mask = QStringLiteral("?l");
    preset.charsets.at(0) = QStringLiteral("?x");
    preset.charsets.at(1) = QStringLiteral("?1");
    QVERIFY(validate().ok());
    preset.mask = QStringLiteral("?2");
    preset.charsets.at(1) = QStringLiteral("?3");
    preset.charsets.at(2) = QStringLiteral("?2");
    result = validate();
    QCOMPARE(result.error, MaskLibrary::ValidationError::InvalidCharset);
    QCOMPARE(result.charsetIndex, 1);
    QVERIFY(result.message.contains(QStringLiteral("references itself")));
}

void TestMaskLibrary::validatePresetRejectsTemplateMaskPaths()
{
    const QString maskFile = scratchFile(QStringLiteral("template-mask.hcmask"));
    QVERIFY(TestEnvironment::writeFile(maskFile, QByteArrayLiteral("?d\n")));

    MaskLibrary::Preset preset;
    preset.mask = maskFile;
    MaskLibrary::ValidationOptions options;
    options.mode = AttackMode::BruteForce;
    options.allowMaskFile = false;
    MaskLibrary::ValidationResult result = MaskLibrary::validatePreset(preset, options);
    QCOMPARE(result.error, MaskLibrary::ValidationError::MaskFileNotAllowed);
    QVERIFY(!result.ok());
}

void TestMaskLibrary::builderStateTracksTokensDirtyAndValidation()
{
    MaskLibrary::Preset seed;
    seed.mask = QStringLiteral("?d?l");
    seed.increment = true;
    seed.incrementMin = 1;
    seed.incrementMax = 2;
    seed.incrementInverse = true;
    MaskBuilderState state(seed);
    QVERIFY(!state.isDirty());
    QCOMPARE(state.mask(), QStringLiteral("?d?l"));

    state.appendToken(MaskLibrary::Pattern::Kind::Custom, QStringLiteral("?1"));
    QVERIFY(state.isDirty());
    QCOMPARE(state.mask(), QStringLiteral("?d?l?1"));
    state.removeToken(2);
    QCOMPARE(state.mask(), QStringLiteral("?d?l"));
    QVERIFY(!state.isDirty());

    state.setIncrement(false, 5, 8, true);
    MaskLibrary::Preset preset = state.preset();
    QVERIFY(!preset.increment);
    QCOMPARE(preset.incrementMin, 0);
    QCOMPARE(preset.incrementMax, 0);
    QVERIFY(!preset.incrementInverse);

    state.setCharset(0, QStringLiteral("?x"));
    state.appendToken(MaskLibrary::Pattern::Kind::Custom, QStringLiteral("?1"));
    QCOMPARE(state.validation(QString(), false).error,
             MaskLibrary::ValidationError::InvalidCharset);
    state.markClean();
    QVERIFY(!state.isDirty());
}

void TestMaskLibrary::builderStateSplitsLiteralsAndMovesTokens()
{
    MaskBuilderState state;
    state.setMask(QStringLiteral("Pass?d?1"));
    QCOMPARE(state.tokens().size(), 6);
    QCOMPARE(state.mask(), QStringLiteral("Pass?d?1"));

    state.moveToken(0, 5);
    QCOMPARE(state.mask(), QStringLiteral("ass?d?1P"));
    state.moveToken(5, 0);
    QCOMPARE(state.mask(), QStringLiteral("Pass?d?1"));

    MaskLibrary::Preset preset;
    preset.mask = QStringLiteral("a??b");
    state.setPreset(preset);
    QCOMPARE(state.tokens().size(), 3);
    QCOMPARE(state.mask(), QStringLiteral("a??b"));
    QVERIFY(!state.isDirty());

    state.moveToken(-1, 0);
    state.moveToken(0, 9);
    QCOMPARE(state.mask(), QStringLiteral("a??b"));

    // A surrogate pair stays one literal token and round-trips.
    const QString emoji = QString::fromUtf8("\xF0\x9F\x98\x80");
    state.setMask(emoji + QStringLiteral("?d"));
    QCOMPARE(state.tokens().size(), 2);
    QCOMPARE(state.mask(), emoji + QStringLiteral("?d"));
}

void TestMaskLibrary::builderStateFailureIsAtomic()
{
    // setPreset documents a failed load as clean with an empty mask.
    MaskLibrary::Preset bad;
    bad.mask = QStringLiteral("?x");
    QString error;
    MaskBuilderState failed;
    QVERIFY(!failed.setPreset(bad, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(failed.tokens().isEmpty());
    QVERIFY(!failed.isDirty());

    // A failed setMask leaves the current positions and baseline untouched.
    MaskBuilderState state;
    state.setPreset(MaskLibrary::Preset{QStringLiteral("?d"), {}, false, 0, 0, false});
    error.clear();
    QVERIFY(!state.setMask(QStringLiteral("?x"), &error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(state.mask(), QStringLiteral("?d"));
    QVERIFY(!state.isDirty());
}

void TestMaskLibrary::tokenMaskIncrementCountsTokenPositions()
{
    MaskLibrary::ValidationOptions options;
    options.mode = AttackMode::TokenMask;
    options.validateIncrement = true;

    // A non-ASCII literal is two single-byte token positions; ?1 is one.
    MaskLibrary::Preset preset;
    preset.mask = QString::fromUtf8("\xC3\xA9?1");
    preset.charsets.at(0) = QStringLiteral("abc");
    preset.increment = true;
    preset.incrementMin = 3;
    QVERIFY(MaskLibrary::validatePreset(preset, options).ok());
    preset.incrementMin = 4;
    QCOMPARE(MaskLibrary::validatePreset(preset, options).error,
             MaskLibrary::ValidationError::InvalidIncrementRange);

    // ?? is one literal token position under Token Mask.
    MaskLibrary::Preset escaped;
    escaped.mask = QStringLiteral("??");
    escaped.increment = true;
    escaped.incrementMin = 1;
    QVERIFY(MaskLibrary::validatePreset(escaped, options).ok());
    escaped.incrementMin = 2;
    QCOMPARE(MaskLibrary::validatePreset(escaped, options).error,
             MaskLibrary::ValidationError::InvalidIncrementRange);
}

int main(int argc, char *argv[])
{
    TestMaskLibrary test;
    return TestEnvironment::run(&test, argc, argv, /*needsGui=*/false);
}

#include "tst_masklibrary.moc"
