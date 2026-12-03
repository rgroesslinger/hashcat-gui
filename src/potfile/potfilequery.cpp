/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

#include "potfilequery.h"

#include "hashcatrunner.h"
#include "hashinput.h"
#include "programdirectory.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

#include <utility>

namespace
{

QStringList queryArgs(QLatin1StringView action, const PotfileQueryInput &input, bool json)
{
    QStringList args;
    args << action << AppConstants::Hashcat::LogfileDisable
         << AppConstants::Hashcat::DeprecatedCheckDisable
         << QStringLiteral("--session=%1").arg(PotfileQuery::uniqueSession());

    if (json) {
        args << AppConstants::Hashcat::Json;
    }
    if (input.parse.hashType >= 0) {
        args << AppConstants::Hashcat::HashTypeShort << QString::number(input.parse.hashType);
    }
    if (input.parse.hashType == AppConstants::Hashcat::RecipeHashType
        && !input.parse.hashRecipe.trimmed().isEmpty()) {
        args << AppConstants::Hashcat::HashRecipe << input.parse.hashRecipe;
    }
    if (input.parse.hexSalt) {
        args << AppConstants::Hashcat::HexSalt;
    }
    if (!input.potfilePath.isEmpty()) {
        args << AppConstants::Hashcat::PotfilePath << input.potfilePath;
    }
    if (input.parse.username) {
        args << AppConstants::Hashcat::Username;
    }
    if (input.hashInput.startsWith(QLatin1Char('-'))) {
        args << AppConstants::Hashcat::OptionTerminator;
    }
    args << input.hashInput;
    return args;
}

} // namespace

QString PotfileQuery::uniqueSession()
{
    return HashcatRunner::uniqueSession(AppConstants::Hashcat::PotfileSessionPrefix);
}

QStringList PotfileQuery::showArgs(const PotfileQueryInput &input)
{
    return queryArgs(AppConstants::Hashcat::Show, input, true);
}

QStringList PotfileQuery::leftArgs(const PotfileQueryInput &input)
{
    return queryArgs(AppConstants::Hashcat::Left, input, false);
}

QString PotfileQuery::resolvePath(const QString &entered, const QString &hashcatPath)
{
    // The same resolution the launch and every path check use.
    return ProgramPath::forHashcat(entered, hashcatPath);
}

QString PotfileQuery::resolveHashInput(const QString &entered, const QString &hashcatPath)
{
    // Only an existing file is a path: bcrypt hashes contain '/' too. The
    // resolution matches the working directory a launch gives hashcat.
    const HashInput input = HashInput::resolve(entered, hashcatPath);
    return input.kind == HashInput::Kind::File ? input.resolved : input.text;
}

QStringList PotfileQuery::defaultPotfileCandidates(const QString &hashcatPath)
{
    if (hashcatPath.isEmpty()) {
        return {};
    }

    const QString directory = ProgramDirectory::forProgram(hashcatPath);
    const QString besideBinary = directory.isEmpty()
                                     ? QString()
                                     : QDir(directory).filePath(QStringLiteral("hashcat.potfile"));
    const QString dataLocation =
        QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    const QString profile =
        dataLocation.isEmpty()
            ? QString()
            : QDir(dataLocation).filePath(QStringLiteral("hashcat/hashcat.potfile"));

    // 8.1.0 keeps an installed Windows copy's potfile in %LOCALAPPDATA% and a
    // portable one beside hashcat.exe; the first existing candidate wins, so
    // the profile file comes first there and beside-binary stays first on
    // Unix. A portable copy with a leftover profile potfile, or an installed
    // copy before its first crack, can show the other file.
    QStringList candidates;
#ifdef Q_OS_WIN
    if (!profile.isEmpty()) {
        candidates << profile;
    }
    if (!besideBinary.isEmpty()) {
        candidates << besideBinary;
    }
#else
    if (!besideBinary.isEmpty()) {
        candidates << besideBinary;
    }
    if (!profile.isEmpty()) {
        candidates << profile;
    }
#endif

    QStringList result;
    for (const QString &candidate : std::as_const(candidates)) {
        const QString canonical = QFileInfo(candidate).canonicalFilePath();
        const QString clean = canonical.isEmpty() ? QDir::cleanPath(candidate) : canonical;
        if (!result.contains(clean)) {
            result << clean;
        }
    }
    return result;
}
