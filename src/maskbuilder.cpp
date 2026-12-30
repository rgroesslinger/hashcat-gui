/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "maskbuilder.h"

#include <utility>

namespace
{
void appendSplitLiteral(QList<MaskLibrary::Pattern::Token> &tokens, const QString &text)
{
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text.at(i).isHighSurrogate() && i + 1 < text.size()
            && text.at(i + 1).isLowSurrogate()) {
            tokens.append({MaskLibrary::Pattern::Kind::Literal, text.mid(i, 2)});
            ++i;
        } else {
            tokens.append({MaskLibrary::Pattern::Kind::Literal, QString(text.at(i))});
        }
    }
}

QList<MaskLibrary::Pattern::Token>
splitLiteralTokens(const QList<MaskLibrary::Pattern::Token> &tokens)
{
    QList<MaskLibrary::Pattern::Token> result;
    for (const MaskLibrary::Pattern::Token &token : tokens) {
        if (token.kind != MaskLibrary::Pattern::Kind::Literal) {
            result.append(token);
            continue;
        }
        appendSplitLiteral(result, token.text);
    }
    return result;
}
} // namespace

MaskBuilderState::MaskBuilderState(const MaskLibrary::Preset &seed)
{
    setPreset(seed);
}

bool MaskBuilderState::setPreset(const MaskLibrary::Preset &preset, QString *error)
{
    m_charsets = preset.charsets;
    m_increment = preset.increment;
    m_incrementMin = preset.incrementMin;
    m_incrementMax = preset.incrementMax;
    m_incrementInverse = preset.incrementInverse;
    const bool ok = setMask(preset.mask, error);
    if (!ok) {
        m_tokens.clear();
    }
    markClean();
    return ok;
}

bool MaskBuilderState::setMask(const QString &mask, QString *error)
{
    if (error) {
        error->clear();
    }
    QString parseError;
    const std::optional<MaskLibrary::Pattern> pattern =
        MaskLibrary::Pattern::parse(mask, &parseError);
    if (!pattern) {
        // A failed replacement leaves the current positions untouched.
        if (error) {
            *error = parseError;
        }
        return false;
    }
    m_tokens = splitLiteralTokens(pattern->tokens());
    return true;
}

void MaskBuilderState::setTokens(const QList<MaskLibrary::Pattern::Token> &tokens)
{
    m_tokens = splitLiteralTokens(tokens);
}

void MaskBuilderState::appendToken(MaskLibrary::Pattern::Kind kind, const QString &text)
{
    if (text.isEmpty()) {
        return;
    }
    if (kind == MaskLibrary::Pattern::Kind::Literal) {
        appendSplitLiteral(m_tokens, text);
        return;
    }
    m_tokens.append({kind, text});
}

void MaskBuilderState::removeToken(int index)
{
    if (index >= 0 && index < m_tokens.size()) {
        m_tokens.removeAt(index);
    }
}

void MaskBuilderState::moveToken(int from, int to)
{
    if (from < 0 || from >= m_tokens.size() || to < 0 || to >= m_tokens.size() || from == to) {
        return;
    }
    const MaskLibrary::Pattern::Token token = m_tokens.takeAt(from);
    m_tokens.insert(to, token);
}

void MaskBuilderState::setCharset(int index, const QString &value)
{
    if (index >= 0 && std::cmp_less(index, m_charsets.size())) {
        m_charsets.at(index) = value;
    }
}

void MaskBuilderState::setCharsets(const std::array<QString, 8> &charsets)
{
    m_charsets = charsets;
}

void MaskBuilderState::setIncrement(bool enabled, int min, int max, bool inverse)
{
    m_increment = enabled;
    m_incrementMin = min;
    m_incrementMax = max;
    m_incrementInverse = inverse;
}

QString MaskBuilderState::mask() const
{
    return MaskLibrary::Pattern::fromTokens(m_tokens).toString();
}

MaskLibrary::Preset MaskBuilderState::preset() const
{
    MaskLibrary::Preset result;
    result.mask = mask();
    result.charsets = m_charsets;
    result.increment = m_increment;
    result.incrementMin = m_incrementMin;
    result.incrementMax = m_incrementMax;
    result.incrementInverse = m_incrementInverse;
    return result.normalized();
}

MaskLibrary::ValidationResult MaskBuilderState::validation(const QString &resolvedHashcatPath,
                                                           bool hexCharset) const
{
    const MaskLibrary::ValidationOptions options = MaskLibrary::validationOptions(
        AttackMode::BruteForce, hexCharset, resolvedHashcatPath, /*literalMaskOnly=*/true);
    return MaskLibrary::validatePreset(preset(), options);
}

bool MaskBuilderState::isDirty() const
{
    return preset() != m_baseline;
}

void MaskBuilderState::markClean()
{
    m_baseline = preset();
}
