/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
// stereo-decision FILE: prints what the stereo layer decides for FILE on a screen that shows two eyes ("pair shape",
// "flat none", ...: StereoDecision::decide). Exit 0; 2 when the file cannot be read; 1 for a wrong call. Used by
// sparky-stereo-look's move of a desktop from Plasma's Image, which keeps such a desktop's look (rows 677 and 676).
#include "stereodecision.h"

#include <QCoreApplication>

#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QStringList arguments = app.arguments();
    if (arguments.size() != 2) {
        std::fprintf(stderr, "Usage: stereo-decision FILE\n");
        return 1;
    }
    const QString decision = StereoDecision::decide(arguments.at(1));
    if (decision.isEmpty()) {
        std::fprintf(stderr, "stereo-decision: %s cannot be read as a picture\n", qPrintable(arguments.at(1)));
        return 2;
    }
    std::printf("%s\n", qPrintable(decision));
    return 0;
}
