/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "stereodecision.h"
#include "stereofilescore.h"

#include <picture.h>
#include <stereo-policy/stereo-policy.h>

#include <QFile>
#include <QFileInfo>
#include <QSize>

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

bool StereoDecision::declaresPair(const QString &file)
{
    if (!QFileInfo(file).isFile()) {
        return false;
    }
    const Stereo::Picture picture = Stereo::Picture::loadPair(file, QSize(64, 64), Stereo::Picture::Options{});
    return picture.isStereo() && (picture.source == Stereo::Picture::Source::FileMark || picture.source == Stereo::Picture::Source::Format);
}

bool StereoDecision::varietySaysFlat(const QString &file)
{
    return StereoFilesCore::varietySaysFlat(file) && !declaresPair(file);
}

bool StereoDecision::shownAsPairOnDesktop(const QString &file, bool enable3D)
{
    if (!enable3D || varietySaysFlat(file)) {
        return false;
    }
    const StereoFilesCore::VarietyMark mark = StereoFilesCore::varietyMark(file);
    int layout = STEREO_POLICY_LAYOUT_NONE;
    int order = STEREO_POLICY_LEFT_FIRST;
    int anaglyph = STEREO_POLICY_ANAGLYPH_NONE;
    if (mark.word.isEmpty() || stereo_policy_read_mark(mark.word.toUtf8().constData(), &layout, &order, &anaglyph) != 1) {
        layout = STEREO_POLICY_LAYOUT_NONE;
        order = STEREO_POLICY_LEFT_FIRST;
        anaglyph = STEREO_POLICY_ANAGLYPH_NONE;
    }
    return showsAsPair(file, layout, order, anaglyph);
}
