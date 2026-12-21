/*
    Copyright (C) 2026 M8NLR

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef UPDATESWAP_H
#define UPDATESWAP_H

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QList>
#include <QString>
#include <filesystem>
#include <system_error>

// Replaces the files of the running app with those of an unpacked release. Windows lets a
// program in use be renamed but not overwritten, so each old file is moved to oldDir first.
// All three folders must be on the same drive. Files that are not in the new release stay.
namespace UpdateSwap {

// A plain rename. QFile::rename() falls back to copying when a file is locked, which would
// leave two copies behind.
inline bool renameFile(const QString &from, const QString &to)
{
    std::error_code ec;
    std::filesystem::rename(std::filesystem::path(from.toStdU16String()), std::filesystem::path(to.toStdU16String()), ec);
    return !ec;
}

inline bool hasFiles(const QString &dir)
{
    return QDirIterator(dir, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories).hasNext();
}

// True when every new file is in place. On any failure the old files are put back.
inline bool apply(const QString &newDir, const QString &appDir, const QString &oldDir, QString *error)
{
    struct Step { QString from, to; };
    QList<Step> done;
    const auto fail = [&](const QString &what) {
        bool restored = true;
        for (int i = done.size() - 1; i >= 0; --i)
            restored = renameFile(done.at(i).to, done.at(i).from) && restored;
        if (error)
            *error = restored ? what : what + QStringLiteral(" Some files could not be put back.");
        return false;
    };
    const auto move = [&](const QString &from, const QString &to) {
        if (!QDir().mkpath(QFileInfo(to).absolutePath()) || !renameFile(from, to))
            return false;
        done.append({from, to});
        return true;
    };

    const QDir source(newDir);
    QStringList files;
    QDirIterator it(newDir, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext())
        files.append(source.relativeFilePath(it.next()));
    if (files.isEmpty())
        return fail(QStringLiteral("The update is empty."));

    for (const QString &rel : std::as_const(files)) {
        const QString target = appDir + QLatin1Char('/') + rel;
        if (QFileInfo::exists(target) && !move(target, oldDir + QLatin1Char('/') + rel))
            return fail(QStringLiteral("Could not replace %1.").arg(rel));
        if (!move(newDir + QLatin1Char('/') + rel, target))
            return fail(QStringLiteral("Could not install %1.").arg(rel));
    }
    return true;
}

} // namespace UpdateSwap

#endif // UPDATESWAP_H
