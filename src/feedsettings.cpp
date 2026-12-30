/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "feedsettings.h"

#include <QRegularExpression>

#include <cmath>
#include <optional>

namespace
{
bool validNumber(const QString &text, qlonglong min, qlonglong max)
{
    bool ok = false;
    const qlonglong value = text.trimmed().toLongLong(&ok);
    return ok && value >= min && value <= max;
}

bool validU64(const QString &text)
{
    if (text.isEmpty()) {
        return false;
    }
    for (const QChar c : text) {
        if (c < QLatin1Char('0') || c > QLatin1Char('9')) {
            return false;
        }
    }
    bool ok = false;
    (void)text.toULongLong(&ok);
    return ok;
}

bool validDecimal(const QString &text, double min, double max)
{
    bool ok = false;
    const double value = text.trimmed().toDouble(&ok);
    return ok && std::isfinite(value) && value >= min && value <= max;
}
} // namespace

std::optional<bool> FeedSettings::boolean(const QString &value)
{
    if (value == QLatin1String("1") || value == QLatin1String("yes")
        || value == QLatin1String("true") || value == QLatin1String("on")) {
        return true;
    }
    if (value == QLatin1String("0") || value == QLatin1String("no")
        || value == QLatin1String("false") || value == QLatin1String("off")) {
        return false;
    }
    return std::nullopt;
}

const FeedSettings::Spec *FeedSettings::firstInvalid(const HashcatOptions &options,
                                                     std::span<const Spec> specs)
{
    for (const Spec &spec : specs) {
        const QString text = value(options, spec).trimmed();
        if (text.isEmpty()) {
            continue;
        }
        switch (spec.kind) {
        case Kind::Number:
            if (!validNumber(text, spec.min, spec.max)) {
                return &spec;
            }
            break;
        case Kind::U64:
            if (!validU64(text)) {
                return &spec;
            }
            break;
        case Kind::Decimal:
            if (!validDecimal(text, spec.decimalMin, spec.decimalMax)) {
                return &spec;
            }
            break;
        case Kind::Boolean:
            if (!boolean(text)) {
                return &spec;
            }
            break;
        case Kind::Text:
            break;
        }
    }
    return nullptr;
}

QStringList FeedSettings::typedKeys(const HashcatOptions &options, std::span<const Spec> specs)
{
    QStringList keys;
    for (const Spec &spec : specs) {
        if (!value(options, spec).trimmed().isEmpty()) {
            keys << QString(spec.key);
        }
    }
    return keys;
}

QStringList FeedSettings::splitSettings(const QString &text)
{
    static const QRegularExpression separator{QStringLiteral("\\s+")};
    return text.split(separator, Qt::SkipEmptyParts);
}

std::array<std::optional<FeedSettings::CharsetOverride>, 8>
FeedSettings::charsetOverrides(const QStringList &settings)
{
    std::array<std::optional<CharsetOverride>, 8> overrides;
    for (const QString &token : settings) {
        if (token.size() < 3 || token.at(0) != QLatin1Char('c')
            || token.at(2) != QLatin1Char('=')) {
            continue;
        }
        const QChar digit = token.at(1);
        if (digit < QLatin1Char('1') || digit > QLatin1Char('8')) {
            continue;
        }
        const int index = digit.digitValue() - 1;
        overrides.at(index) = CharsetOverride{token, token.mid(3)};
    }
    return overrides;
}

std::array<QString, 8> FeedSettings::applyCharsetOverrides(std::array<QString, 8> charsets,
                                                           bool tokenMask,
                                                           const QStringList &settings)
{
    if (!tokenMask) {
        return charsets;
    }
    const auto overrides = charsetOverrides(settings);
    for (std::size_t i = 0; i < overrides.size(); ++i) {
        if (const auto &override = overrides.at(i)) {
            charsets.at(i) = override->value;
        }
    }
    return charsets;
}

std::array<QString, 8> FeedSettings::effectiveCharsets(const HashcatOptions &options)
{
    std::array<QString, 8> charsets{};
    for (std::size_t i = 0; i < options.customCharsets.size(); ++i) {
        const auto &charset = options.customCharsets.at(i);
        if (charset.enabled && !charset.value.isEmpty()) {
            charsets.at(i) = charset.value;
        }
    }
    return applyCharsetOverrides(charsets, options.attackMode == AttackMode::TokenMask,
                                 options.tokenMaskExtraSettings);
}
