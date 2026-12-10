/*
    SPDX-FileCopyrightText: 2013 Marco Martin <mart@kde.org>
    SPDX-FileCopyrightText: 2014 Sebastian Kügler <sebas@kde.org>
    SPDX-FileCopyrightText: 2014 Kai Uwe Broulik <kde@privat.broulik.de>
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import org.kde.plasma.wallpapers.image as Wallpaper
import org.sparky.stereo as Stereo
import org.sparky.wallpapers.stereoimage as StereoImage

/**
 * A still picture that may be a stereo pair.
 *
 * The shared policy (org.sparky.stereo, libstereo-layer) decides whether the file is a pair:
 * its mark (MPO, JPS, PNG sTER, a marked JPEG), then Stereo Variety's layout word, its format, and for an unmarked
 * picture its content.
 * A pair gets its own surface below the desktop, declared full side by side, on a screen that shows two eyes;
 * on a 2D screen it draws its left view and declares nothing. Icons and widgets stay on the desktop's surface.
 * An ordinary picture is drawn by the same image item as the Image wallpaper, so nothing changes for it.
 */
BaseMediaComponent {
    id: stereoImageComponent

    readonly property int status: stereoPicture.stereo ? Image.Ready : mainImage.status

    blurSource: blurLoader.item

    /**
     * A wallpaper package ships its stereo pairs beside its flat pictures: contents/stereo/<2w>x<h>.pns, any number
     * of them at any size. For a package's picture the pair whose view is nearest the screen is taken, as the Image
     * wallpaper takes the package's picture nearest the screen. A plain file is its own source.
     */
    function stereoSource(source: url): url {
        const pair = StereoImage.StereoFiles.pairForPackagePicture(source, stereoImageComponent.sourceSize);
        return pair.toString() !== "" ? pair : source;
    }

    // Stereo Variety's own layout word (Xmp.variety.stereo in the file, or its sidecar file when it could not write
    // into the file), as the layer's packing: the layer applies it only where the file has no mark of its own, so
    // sTER, the JPS descriptor and MPO still decide.
    readonly property var varietyMark: StereoImage.StereoFiles.varietyMark(stereoPicture.source)

    // This desktop's "Enable 3D" (the stereo layer's switch of a program, kept in the wallpaper's settings): off, every
    // picture is shown as the file is, flat, by the same image item as the Image wallpaper.
    property bool enable3D: true

    // Stereo Variety says "mono" for a picture of a source it knows to be flat, and writes it only for a file with no mark
    // of its own: such a picture is shown as the file is, before the layer's shape or colours would decide, unless the
    // person chose its 3D Input Format (the per-file choice, which the layer applies over any word).
    readonly property bool varietySaysFlat: StereoImage.StereoFiles.varietySaysFlat(stereoPicture.source)

    Wallpaper.TransientImage {
        id: mainImage
        anchors.fill: parent
        visible: !stereoPicture.stereo

        fillMode: stereoImageComponent.fillMode
        source: stereoImageComponent.source
    }

    Stereo.StereoPicture {
        id: stereoPicture
        anchors.fill: parent
        visible: stereo

        source: stereoImageComponent.stereoSource(stereoImageComponent.source)
        inputLayout: stereoImageComponent.varietyMark.known ? stereoImageComponent.varietyMark.layout : 0
        inputOrder: stereoImageComponent.varietyMark.known ? stereoImageComponent.varietyMark.order : 0
        anaglyph: stereoImageComponent.varietyMark.known ? stereoImageComponent.varietyMark.anaglyph : 0
        // Picture::View: Stereo (0) as the layer decides, Mono (3) the file as one picture
        view: !stereoImageComponent.enable3D || stereoImageComponent.varietySaysFlat ? 3 : 0
        // The library fits one view inside the item; "Scaled and cropped" asks for the zoom that fills it.
        zoom: {
            if (!stereo || stereoImageComponent.fillMode !== Image.PreserveAspectCrop
                || pictureSize.width < 1 || pictureSize.height < 1 || width < 1 || height < 1) {
                return 1;
            }
            const fit = Math.min(width / pictureSize.width, height / pictureSize.height);
            return Math.max(width / (pictureSize.width * fit), height / (pictureSize.height * fit));
        }
    }

    Loader {
        id: blurLoader
        anchors.fill: parent
        z: 0
        active: stereoImageComponent.blurEnabled
        sourceComponent: Image {
            asynchronous: true
            cache: false
            autoTransform: true
            fillMode: Image.PreserveAspectCrop
            source: mainImage.source
            sourceSize: mainImage.sourceSize
            visible: false // will be rendered by the blur
        }
    }
}
