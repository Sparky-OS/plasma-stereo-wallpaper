/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "stereofiles.h"
#include "stereodecision.h"

#include <stereo-policy/stereo-policy.h>

QUrl StereoFiles::pairForPackagePicture(const QUrl &picture, const QSize &target) const
{
    if (!picture.isLocalFile()) {
        return {};
    }
    const QString pair = StereoFilesCore::pairForPackagePicture(picture.toLocalFile(), target);
    return pair.isEmpty() ? QUrl() : QUrl::fromLocalFile(pair);
}

QVariantMap StereoFiles::varietyMark(const QUrl &file) const
{
    QVariantMap result{{QStringLiteral("known"), false}};
    if (!file.isLocalFile()) {
        return result;
    }
    const StereoFilesCore::VarietyMark mark = StereoFilesCore::varietyMark(file.toLocalFile());
    int layout = STEREO_POLICY_LAYOUT_NONE;
    int order = STEREO_POLICY_LEFT_FIRST;
    int anaglyph = STEREO_POLICY_ANAGLYPH_NONE;
    const bool known = !mark.word.isEmpty() && stereo_policy_read_mark(mark.word.toUtf8().constData(), &layout, &order, &anaglyph) == 1;
    result.insert(QStringLiteral("word"), mark.word);
    result.insert(QStringLiteral("from"), mark.from);
    result.insert(QStringLiteral("known"), known);
    result.insert(QStringLiteral("layout"), known ? layout : int(STEREO_POLICY_LAYOUT_NONE));
    result.insert(QStringLiteral("order"), known ? order : int(STEREO_POLICY_LEFT_FIRST));
    result.insert(QStringLiteral("anaglyph"), known ? anaglyph : int(STEREO_POLICY_ANAGLYPH_NONE));
    return result;
}

bool StereoFiles::varietySaysFlat(const QUrl &file) const
{
    return file.isLocalFile() && StereoFilesCore::varietySaysFlat(file.toLocalFile());
}

bool StereoFiles::showsAsPair(const QUrl &file, bool enable3D) const
{
    if (!enable3D || !file.isLocalFile() || varietySaysFlat(file)) {
        return false;
    }
    const QVariantMap mark = varietyMark(file);
    const bool known = mark.value(QStringLiteral("known")).toBool();
    return StereoDecision::showsAsPair(file.toLocalFile(),
                                       known ? mark.value(QStringLiteral("layout")).toInt() : 0,
                                       known ? mark.value(QStringLiteral("order")).toInt() : 0,
                                       known ? mark.value(QStringLiteral("anaglyph")).toInt() : 0);
}
