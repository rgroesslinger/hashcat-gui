/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#ifndef MASKBUILDER_H
#define MASKBUILDER_H

#include "masklibrary.h"

#include <QList>
#include <QString>
#include <array>

// Editable builder state: tokens, charsets, increment and baseline.
class MaskBuilderState
{
public:
    explicit MaskBuilderState(const MaskLibrary::Preset &seed = {});

    // Replaces the whole content and takes it as the clean baseline. A mask
    // that does not parse leaves an empty mask, and the load is still clean.
    bool setPreset(const MaskLibrary::Preset &preset, QString *error = nullptr);
    // Replaces only the position list on success; does not change the
    // baseline. A failed parse leaves the positions and baseline untouched.
    bool setMask(const QString &mask, QString *error = nullptr);

    [[nodiscard]] const QList<MaskLibrary::Pattern::Token> &tokens() const
    {
        return m_tokens;
    }
    void setTokens(const QList<MaskLibrary::Pattern::Token> &tokens);
    void appendToken(MaskLibrary::Pattern::Kind kind, const QString &text);
    void removeToken(int index);
    void moveToken(int from, int to);

    [[nodiscard]] const std::array<QString, 8> &charsets() const
    {
        return m_charsets;
    }
    void setCharset(int index, const QString &value);
    void setCharsets(const std::array<QString, 8> &charsets);

    [[nodiscard]] bool increment() const
    {
        return m_increment;
    }
    [[nodiscard]] int incrementMin() const
    {
        return m_incrementMin;
    }
    [[nodiscard]] int incrementMax() const
    {
        return m_incrementMax;
    }
    [[nodiscard]] bool incrementInverse() const
    {
        return m_incrementInverse;
    }
    void setIncrement(bool enabled, int min, int max, bool inverse);

    [[nodiscard]] QString mask() const;
    [[nodiscard]] MaskLibrary::Preset preset() const;
    [[nodiscard]] MaskLibrary::ValidationResult validation(const QString &resolvedHashcatPath,
                                                           bool hexCharset) const;

    [[nodiscard]] bool isDirty() const;
    void markClean();

private:
    QList<MaskLibrary::Pattern::Token> m_tokens;
    std::array<QString, 8> m_charsets{};
    bool m_increment = false;
    int m_incrementMin = 0;
    int m_incrementMax = 0;
    bool m_incrementInverse = false;
    MaskLibrary::Preset m_baseline;
};

#endif // MASKBUILDER_H
