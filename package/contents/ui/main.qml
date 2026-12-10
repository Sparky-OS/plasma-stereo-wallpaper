/*
    SPDX-FileCopyrightText: 2013 Marco Martin <mart@kde.org>
    SPDX-FileCopyrightText: 2014 Sebastian Kügler <sebas@kde.org>
    SPDX-FileCopyrightText: 2014 Kai Uwe Broulik <kde@privat.broulik.de>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.wallpapers.image as Wallpaper
import org.kde.plasma.plasmoid

WallpaperItem {
    id: root

    // used by WallpaperInterface for drag and drop
    onOpenUrlRequested: (url) => {
        if (root.pluginName === "org.sparky.stereoimage") {
            const result = imageWallpaper.addUsersWallpaper(url);
            if (result.length > 0) {
                // Can be a file or a folder (KPackage)
                root.configuration.Image = result;
            }
        } else {
            imageWallpaper.addSlidePath(url);
            // Save drag and drop result
            root.configuration.SlidePaths = imageWallpaper.slidePaths;
        }
        root.configuration.writeConfig();
    }

    contextualActions: root.pluginName === "org.kde.slideshow" ? [openWallpaperAction, imageWallpaper.nextSlideAction] : []

    PlasmaCore.Action {
        id: openWallpaperAction
        text: i18nd("plasma_wallpaper_org.kde.image", "Open Wallpaper Image")
        icon.name: "document-open"
        onTriggered: imageView.mediaProxy.openModelImage();
    }

    Connections {
		enabled: root.pluginName === "org.kde.slideshow"
        target: Qt.application
        function onAboutToQuit() {
            root.configuration.writeConfig(); // Save the last position
        }
    }

    Component.onCompleted: {
        // In case plasmashell crashes when the config dialog is opened
        root.configuration.PreviewImage = "null";
        root.loading = true; // delays ksplash until the wallpaper has been loaded
    }

    ImageStackView {
        id: imageView
        anchors.fill: parent

        fillMode: root.configuration.FillMode
        configColor: root.configuration.Color
        blur: root.configuration.Blur
        forceImageAnimation: root.configuration.ForceImageAnimation
        enable3D: root.configuration.Enable3D
        keepFlatPicture: root.configuration.KeepFlatPicture
        fileChoiceRevision: root.configuration.FileChoiceRevision

        source: {
            if (root.pluginName === "org.kde.slideshow") {
                return imageWallpaper.image;
            }
            if (root.configuration.PreviewImage !== "null") {
                return root.configuration.PreviewImage;
            }
            return root.configuration.Image;
        }
        sourceSize: Qt.size(root.width * Screen.devicePixelRatio, root.height * Screen.devicePixelRatio)
        wallpaperInterface: root

        Wallpaper.ImageBackend {
            id: imageWallpaper

            // Not using root.configuration.Image to avoid binding loop warnings
            configMap: root.configuration
            usedInConfig: false
            //the oneliner of difference between image and slideshow wallpapers
            renderingMode: (root.pluginName === "org.sparky.stereoimage") ? Wallpaper.ImageBackend.SingleImage : Wallpaper.ImageBackend.SlideShow
            dynamicMode: root.configuration.DynamicMode
            targetSize: imageView.sourceSize
            slidePaths: root.configuration.SlidePaths
            slideTimer: root.configuration.SlideInterval
            slideshowMode: root.configuration.SlideshowMode
            slideshowFoldersFirst: root.configuration.SlideshowFoldersFirst
            uncheckedSlides: root.configuration.UncheckedSlides

            // Invoked from C++
            function writeImageConfig(newImage: string) {
                configMap.Image = newImage;
            }
        }
    }

    // The selected wallpaper could not be used: say so and why, keep the selection, and offer the default as a choice.
    WallpaperProblem {
        anchors.fill: parent
        visible: imageView.problem !== ""
        text: imageView.problem === "unknown-provider"
            ? i18nd("plasma_wallpaper_org.sparky.stereoimage", "The Stereo Image wallpaper cannot use the wallpaper you selected")
            : i18nd("plasma_wallpaper_org.sparky.stereoimage", "The Stereo Image wallpaper could not load the picture you selected")
        explanation: imageView.problem === "unknown-provider"
            ? i18nd("plasma_wallpaper_org.sparky.stereoimage", "The kind of source %1 is not known to the wallpaper. Your selection is kept. Choose another wallpaper in the wallpaper settings, or use the default wallpaper now.", imageView.problemSource)
            : i18nd("plasma_wallpaper_org.sparky.stereoimage", "The file %1 could not be loaded. Your selection is kept. Choose another wallpaper in the wallpaper settings, or use the default wallpaper now.", imageView.problemSource)
        actionText: i18nd("plasma_wallpaper_org.sparky.stereoimage", "Use the default wallpaper")
        onUseDefaultRequested: imageView.useDefaultWallpaper()
    }

    Component.onDestruction: {
        if (root.pluginName === "org.kde.slideshow") {
            root.configuration.writeConfig(); // Save the last position
        }
    }
}
