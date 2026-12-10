/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
// What the stereo layer decides for the pictures the look's move meets (rows 677 and 676, continuation 5): an unmarked
// picture inside the shape band is a pair by its shape, an unmarked 16:9 one is flat, a marked pair (PNG sTER) is a pair
// by its mark, the person's per-file "side by side" makes a pair of any picture, a file that is not a picture is said;
// whether the settings page says the picture is shown as a pair (Variety's packing, the person's "Not 3D"), and
// Stereo Variety's "mono" after the file's own mark and the person's choice.
#include "stereodecision.h"

#include <stereo-policy/stereo-policy.h>

#include <QFile>
#include <QImage>
#include <QPainter>
#include <QTemporaryDir>
#include <QTest>
#include <QtEndian>
#include <zlib.h>

class StereoDecisionTest : public QObject
{
    Q_OBJECT
    QTemporaryDir m_dir;

    // a picture with some content: a gradient and a few shapes (no colours an anaglyph would have)
    QString picture(const QString &name, int width, int height)
    {
        QImage image(width, height, QImage::Format_RGB32);
        QPainter p(&image);
        QLinearGradient g(0, 0, width, height);
        g.setColorAt(0, QColor(120, 115, 105));
        g.setColorAt(1, QColor(160, 150, 140));
        p.fillRect(image.rect(), g);
        for (int i = 0; i < 12; ++i) {
            p.fillRect(QRect(i * width / 12, height / 3, width / 30, height / 2), QColor(90 + i * 3, 85 + i * 3, 80 + i * 3));
        }
        p.end();
        const QString path = m_dir.filePath(name);
        if (!image.save(path)) {
            qFatal("cannot write %s", qPrintable(path));
        }
        return path;
    }
    // the same picture with a PNG sTER chunk (PNG Extensions 1.4.0, 3.6; mode 1: the left eye's view first) after IHDR
    QString withSter(const QString &source, const QString &name)
    {
        QFile in(source);
        if (!in.open(QIODevice::ReadOnly)) {
            qFatal("cannot read %s", qPrintable(source));
        }
        QByteArray png = in.readAll();
        const QByteArray data(1, '\1');
        QByteArray chunk(4, '\0');
        qToBigEndian<quint32>(1, chunk.data());
        chunk += "sTER" + data;
        quint32 crc = crc32(0, reinterpret_cast<const Bytef *>(chunk.constData() + 4), 5);
        char crcBytes[4];
        qToBigEndian<quint32>(crc, crcBytes);
        chunk += QByteArray(crcBytes, 4);
        png.insert(8 + 25, chunk); // the signature, then IHDR (length, type, 13 bytes, CRC)
        const QString path = m_dir.filePath(name);
        QFile out(path);
        if (!out.open(QIODevice::WriteOnly) || out.write(png) != png.size()) {
            qFatal("cannot write %s", qPrintable(path));
        }
        return path;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        // the person's per-file store of this test, never the account's
        qputenv("XDG_STATE_HOME", QFile::encodeName(m_dir.filePath(QStringLiteral("state"))));
    }

    void decide_data()
    {
        QTest::addColumn<QString>("file");
        QTest::addColumn<QString>("decision");
        QTest::newRow("unmarked ultrawide 3440x1440") << picture(QStringLiteral("ultrawide.png"), 3440, 1440) << QStringLiteral("pair shape");
        QTest::newRow("unmarked 16:9") << picture(QStringLiteral("wide.png"), 1920, 1080) << QStringLiteral("flat none");
        QTest::newRow("marked pair") << withSter(picture(QStringLiteral("pair-source.png"), 3840, 1080), QStringLiteral("pair.pns"))
                                     << QStringLiteral("pair file-mark");
    }
    void decide()
    {
        QFETCH(QString, file);
        QFETCH(QString, decision);
        QCOMPARE(StereoDecision::decide(file), decision);
    }

    void personsChoice()
    {
        const QString file = picture(QStringLiteral("chosen.png"), 1920, 1080);
        struct stereo_policy_file_choice choice{};
        choice.layout = STEREO_POLICY_LAYOUT_SIDE_BY_SIDE;
        QCOMPARE(stereo_policy_set_file_choice(QFile::encodeName(file).constData(), &choice), 0);
        QCOMPARE(StereoDecision::decide(file), QStringLiteral("pair user"));
    }

    void notAPicture()
    {
        QCOMPARE(StereoDecision::decide(m_dir.filePath(QStringLiteral("missing.jpg"))), QString());
        QFile text(m_dir.filePath(QStringLiteral("text.jpg")));
        QVERIFY(text.open(QIODevice::WriteOnly));
        QCOMPARE(text.write("not a picture"), qint64(13));
        text.close();
        QCOMPARE(StereoDecision::decide(text.fileName()), QString());
        QVERIFY(!StereoDecision::showsAsPair(text.fileName(), 0, 0, 0));
    }

    // the layer's answer before any pixel: a mark or a format of the file's own
    void declaresPair()
    {
        QVERIFY(StereoDecision::declaresPair(withSter(picture(QStringLiteral("declared-source.png"), 3840, 1080), QStringLiteral("declared.pns"))));
        QVERIFY(!StereoDecision::declaresPair(picture(QStringLiteral("declared-ultrawide.png"), 3440, 1440)));
        QVERIFY(!StereoDecision::declaresPair(picture(QStringLiteral("declared-wide.png"), 1920, 1080)));
        QVERIFY(!StereoDecision::declaresPair(m_dir.filePath(QStringLiteral("missing.png"))));
    }

    // Stereo Variety's word "mono" (its sidecar here): the file's own mark first, the person's choice over the word
    void varietyWord()
    {
        const auto withWord = [](const QString &file) {
            QFile sidecar(file + QStringLiteral(".metadata.json"));
            if (!sidecar.open(QIODevice::WriteOnly) || sidecar.write("{\"stereo\": \"mono\"}") < 0) {
                qFatal("cannot write the sidecar of %s", qPrintable(file));
            }
            return file;
        };
        const QString flat = withWord(picture(QStringLiteral("bing-ultrawide.png"), 3440, 1440));
        QVERIFY(StereoDecision::varietySaysFlat(flat));
        QVERIFY(!StereoDecision::shownAsPairOnDesktop(flat, true));
        // a correction the person saved into the file (a mark of its own) is shown, whatever Variety's word
        const QString saved = withWord(withSter(picture(QStringLiteral("saved-source.png"), 3840, 1080), QStringLiteral("saved.pns")));
        QVERIFY(!StereoDecision::varietySaysFlat(saved));
        QVERIFY(StereoDecision::shownAsPairOnDesktop(saved, true));
        QVERIFY(!StereoDecision::shownAsPairOnDesktop(saved, false));
        // the person's per-file choice over the word
        const QString chosen = withWord(picture(QStringLiteral("bing-chosen.png"), 3440, 1440));
        struct stereo_policy_file_choice choice{};
        choice.layout = STEREO_POLICY_LAYOUT_SIDE_BY_SIDE;
        QCOMPARE(stereo_policy_set_file_choice(QFile::encodeName(chosen).constData(), &choice), 0);
        QVERIFY(!StereoDecision::varietySaysFlat(chosen));
        QVERIFY(StereoDecision::shownAsPairOnDesktop(chosen, true));
    }

    // what the settings page tells the layer's menu: shown as a pair on a screen that shows two eyes
    void showsAsPair()
    {
        const int none = STEREO_POLICY_LAYOUT_NONE;
        QVERIFY(StereoDecision::showsAsPair(picture(QStringLiteral("shown-ultrawide.png"), 3440, 1440), none, 0, 0));
        const QString wide = picture(QStringLiteral("shown-wide.png"), 1920, 1080);
        QVERIFY(!StereoDecision::showsAsPair(wide, none, 0, 0));
        // the packing the wallpaper passes for Stereo Variety's word (half side by side in a 16:9 file)
        QVERIFY(StereoDecision::showsAsPair(wide, STEREO_POLICY_LAYOUT_SIDE_BY_SIDE, STEREO_POLICY_LEFT_FIRST, 0));
        // the person's "Not 3D" for the file wins over the shape
        const QString flat = picture(QStringLiteral("shown-not3d.png"), 3440, 1440);
        struct stereo_policy_file_choice choice{};
        choice.view = STEREO_POLICY_VIEW_MONO;
        QCOMPARE(stereo_policy_set_file_choice(QFile::encodeName(flat).constData(), &choice), 0);
        QVERIFY(!StereoDecision::showsAsPair(flat, none, 0, 0));
    }
};

QTEST_GUILESS_MAIN(StereoDecisionTest)
#include "stereodecisiontest.moc"
