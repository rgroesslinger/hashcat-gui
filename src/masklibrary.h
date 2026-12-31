/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef MASKLIBRARY_H
#define MASKLIBRARY_H

#include "hashcatoptions.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>
#include <array>
#include <cstdint>
#include <optional>

// The UI independent data behind the mask library: the built-in charset
// reference, ready-to-use templates and a small mask-position model. Nothing
// here knows about widgets or the command line.
class MaskLibrary
{
    Q_DECLARE_TR_FUNCTIONS(MaskLibrary)

public:
    struct Charset {
        QString token;
        QString characters;
        QString range;
    };

    // Everything that describes a mask attack: what the builder edits, a
    // template stores and applying writes into the attack form.
    struct Preset {
        QString mask;
        std::array<QString, 8> charsets{};
        bool increment = false;
        int incrementMin = 0;
        int incrementMax = 0;
        bool incrementInverse = false;

        // Bounds have no meaning while incrementing is off.
        [[nodiscard]] Preset normalized() const;
        [[nodiscard]] bool operator==(const Preset &) const = default;
    };

    // A named preset.
    enum class TemplateCategory : std::uint8_t {
        Numbers,
        Lowercase,
        MixedCase,
        Alphanumeric,
        Hexadecimal,
        PrefixSuffix,
        Special,
        Custom,
        User,
    };

    struct Template : Preset {
        TemplateCategory category = TemplateCategory::User;
        QString title;
        QString description;
        // One representative candidate the mask can produce, shown next to
        // the mask. A test checks it against the mask and charsets.
        // Templates stay ASCII-only: hashcat positions are bytes, so a
        // non-ASCII example would not be a candidate the mask can produce.
        QString example;
    };

    // Why a charset value cannot be expanded. None is a valid expansion,
    // FileValue is unknown rather than invalid: the slot names a file, or
    // depends on one, so its bytes are hashcat's to read.
    enum class CharsetError : std::uint8_t {
        None,
        InvalidToken,     // unknown token or a trailing ?
        UndefinedCharset, // a reference to a later slot or one with no bytes yet
        InvalidHex,       // odd length or a non-hex literal under --hex-charset
        FileValue,        // the slot itself names a file, or depends on one
    };

    // The byte set of custom charset `index` (0-based), as hashcat expands it:
    // slots in order, built-in tokens, ?1-?8 references to what is already
    // accumulated, the literal ? via ??, UTF-8 literal bytes or hex byte pairs
    // under --hex-charset. Nullopt means the bytes are unknown (FileValue) or
    // the value is invalid; error explains it and errorKind names the reason.
    static std::optional<QSet<int>> expandedCharsetBytes(const std::array<QString, 8> &charsets,
                                                         int index, bool hexCharset,
                                                         const QString &resolvedHashcatPath,
                                                         QString *error,
                                                         CharsetError *errorKind = nullptr);

    static const QList<Charset> &builtinCharsets();
    static QString charsetReference();
    static QString charsetNotes(AttackMode mode);
    static const QList<Template> &templates();

    // What path hashcat sees for a mask or charset value.
    struct PathState {
        bool exists = false;
        bool directory = false;
        bool regularFile = false;
        bool readable = false;
        qint64 size = -1;
    };
    static PathState pathState(const QString &value, const QString &resolvedHashcatPath);

    // Shared validation result for masks, charsets and increment bounds.
    enum class ValidationError : std::uint8_t {
        None,
        EmptyMask,
        InvalidMask,
        MaskTooLong,
        InvalidCharset,
        InvalidMaskFile,
        MaskFileNotAllowed,
        MaskFileWithCharset,
        InvalidCharsetFile,
        InvalidIncrementRange,
    };

    struct ValidationOptions {
        AttackMode mode = AttackMode::BruteForce;
        bool hexCharset = false;
        bool allowMaskFile = false;
        bool allowMarkers = false;
        bool validateIncrement = true;
        QString resolvedHashcatPath;
    };

    struct ValidationResult {
        ValidationError error = ValidationError::None;
        // 0-based charset row for charset errors, -1 otherwise.
        int charsetIndex = -1;
        QString offendingValue;
        QString message;
        bool maskIsFile = false;

        [[nodiscard]] bool ok() const
        {
            return error == ValidationError::None;
        }
    };

    // Builds a preset from collected options and effective charsets.
    static Preset presetFromOptions(const HashcatOptions &options,
                                    const std::array<QString, 8> &charsets);
    // Writes mask, charsets and increment state into options.
    static void applyPresetToOptions(const Preset &preset, HashcatOptions &options);
    // Validation flags implied by the mode; literalMaskOnly rejects mask files.
    static ValidationOptions validationOptions(AttackMode mode, bool hexCharset,
                                               const QString &resolvedHashcatPath,
                                               bool literalMaskOnly = false);

    // Validates a preset with the current mask/charset file semantics.
    static ValidationResult validatePreset(const Preset &preset, const ValidationOptions &options);
    // Validates only the eight charset slots (for modes without a mask field).
    // In Token Mask, referencedSlots limits checks to the mask's reached slots.
    static ValidationResult validateCharsets(const std::array<QString, 8> &charsets,
                                             const ValidationOptions &options,
                                             const QSet<int> *referencedSlots = nullptr);

    // File-dialog filters. Token Mask reads arbitrary line-per-token lists,
    // so it does not offer the .hcchr spelling.
    static QString maskFileFilter();
    static QString charsetFileFilter(AttackMode mode);

    // hashcat's mask processor holds 256 positions at most; charset files
    // are read through a 1024-byte buffer, leaving 1022 usable bytes.
    static constexpr int MaxMaskPositions = 256;
    static constexpr qint64 MaxCharsetFileBytes = 1022;

    // Empty unless incrementing is enabled with both bounds set and min > max,
    // or - when positionCount is known - the range leaves no length of the
    // mask (hashcat refuses a mask shorter than the minimum).
    static QString validateIncrementRange(bool increment, int incrementMin, int incrementMax,
                                          int positionCount = -1);

    // The increment bounds resolved for a mask of positionCount positions the
    // way hashcat reads them: 0 means unset (min 1, max the mask length), and
    // only the max is clamped down to the mask length. valid is false when no
    // length remains.
    struct IncrementLengths {
        bool valid = false;
        int min = 0;
        int max = 0;
    };
    static IncrementLengths incrementLengths(int incrementMin, int incrementMax, int positionCount);

    // What the ?w/?q markers of attack mode 12 are in a mask.
    struct MaskMarkers {
        int word = 0;
        int second = 0;
        bool secondBeforeWord = false;
    };
    static MaskMarkers maskMarkers(const QString &mask);

    // A mask split into positions. Literal runs are kept together; formatting
    // escapes every literal `?` as `??`.
    class Pattern
    {
    public:
        enum class Kind : std::uint8_t {
            Builtin,
            Custom,
            Literal,
        };

        struct Token {
            Kind kind = Kind::Literal;
            QString text;
        };

        // One hashcat position after literal runs are split into their bytes
        // (UTF-8, or hex byte pairs under hexCharset).
        struct Position {
            enum class Kind : std::uint8_t {
                Literal,
                Builtin,
                Custom,
            };
            Kind kind = Kind::Literal;
            // Kind::Literal: the byte value.
            int byte = 0;
            // Kind::Builtin/Custom: the token letter after '?'.
            QChar token;
        };

        static std::optional<Pattern> parse(const QString &mask, QString *error = nullptr,
                                            bool allowMarkers = false);
        static Pattern fromTokens(const QList<Token> &tokens);

        // The positions in order, excluding ?w/?q markers (they place words
        // but hold no charset position). Nullopt when a literal run is not a
        // valid sequence of hex byte pairs under hexCharset; error explains it.
        [[nodiscard]] std::optional<QList<Position>> positions(bool hexCharset,
                                                               QString *error = nullptr) const;
        [[nodiscard]] const QList<Token> &tokens() const;
        [[nodiscard]] QString toString() const;
        [[nodiscard]] bool isEmpty() const;

    private:
        QList<Token> m_tokens;
    };
};

#endif // MASKLIBRARY_H
