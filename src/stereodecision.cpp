/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "stereodecision.h"

#include <picture.h>

#include <QFileInfo>

QString StereoDecision::decide(const QString &file)
{
    if (!QFileInfo(file).isFile()) {
        return {};
    }
    const Stereo::Picture picture = Stereo::Picture::load(file, Stereo::Picture::Options{}, Stereo::OutputMode::Stereo);
    if (picture.original.isNull() && !picture.isStereo()) {
        return {};
    }
    static const char *const sources[] = {"none", "file-mark", "user", "format", "detection", "shape"};
    const int source = int(picture.source);
    const QString by = source >= 0 && source < int(std::size(sources)) ? QString::fromLatin1(sources[source]) : QStringLiteral("none");
    return (picture.isStereo() ? QStringLiteral("pair ") : QStringLiteral("flat ")) + by;
}
