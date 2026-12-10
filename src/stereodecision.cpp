/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "stereodecision.h"

#include <picture.h>

#include <QFileInfo>

bool StereoDecision::showsAsPair(const QString &file, int inputLayout, int inputOrder, int anaglyph)
{
    if (!QFileInfo(file).isFile()) {
        return false;
    }
    Stereo::Picture::Options options;
    // the values the StereoPicture item accepts (stereo-layer, quick/pictureitem.cpp), anything else left at its default
    using Layout = Stereo::Picture::Layout;
    if (inputLayout >= 0
        && (inputLayout <= int(Layout::SideBySideQuincunx)
            || (inputLayout >= int(Layout::DepthSideBySide) && inputLayout <= int(Layout::DepthBackground)))) {
        options.inputLayout = Stereo::Picture::Layout(inputLayout);
    }
    if (inputOrder >= 0 && inputOrder <= 1) {
        options.inputOrder = Stereo::Picture::EyeOrder(inputOrder);
    }
    if (anaglyph >= 0 && anaglyph <= int(Stereo::Picture::AnaglyphColorPair::AmberBlue)) {
        options.anaglyph = Stereo::Picture::AnaglyphColorPair(anaglyph);
    }
    return Stereo::Picture::load(file, options, Stereo::OutputMode::Stereo).isStereo();
}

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
