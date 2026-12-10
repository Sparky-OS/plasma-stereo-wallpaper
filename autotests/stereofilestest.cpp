/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "stereofilescore.h"

#include <stereo-policy/stereo-policy.h>

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QtEndian>

class StereoFilesTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

    QString touch(const QString &relative, const QByteArray &data = QByteArray("x"))
    {
        const QString path = m_dir.filePath(relative);
        QDir().mkpath(QFileInfo(path).path());
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly) || f.write(data) != data.size()) {
            qFatal("cannot write %s", qPrintable(path));
        }
        return path;
    }

    static QByteArray xmp(const QString &body)
    {
        return QStringLiteral("<?xpacket begin=\"\" id=\"W5M0MpCehiHzreSzNTczkc9d\"?><x:xmpmeta xmlns:x=\"adobe:ns:meta/\">"
                              "<rdf:RDF xmlns:rdf=\"http://www.w3.org/1999/02/22-rdf-syntax-ns#\">%1</rdf:RDF></x:xmpmeta>"
                              "<?xpacket end=\"w\"?>")
            .arg(body)
            .toUtf8();
    }

    static QByteArray jpegWithApp1(const QByteArray &packet)
    {
        QByteArray app0 = QByteArray("\xff\xe0", 2);
        const QByteArray jfif("JFIF\0\x01\x01\0\0\x01\0\x01\0\0", 14);
        app0 += QByteArray(1, '\0');
        app0 += char(2 + jfif.size());
        app0 += jfif;
        const QByteArray payload = QByteArray("http://ns.adobe.com/xap/1.0/", 29) + packet;
        QByteArray app1("\xff\xe1", 2);
        char length[2];
        qToBigEndian<quint16>(quint16(2 + payload.size()), length);
        app1 += QByteArray(length, 2) + payload;
        return QByteArray("\xff\xd8", 2) + app0 + app1 + QByteArray("\xff\xda\0\x02\xff\xd9", 6);
    }

    static QByteArray pngChunk(const QByteArray &type, const QByteArray &data)
    {
        char length[4];
        qToBigEndian<quint32>(quint32(data.size()), length);
        return QByteArray(length, 4) + type + data + QByteArray(4, '\0');
    }

    static QByteArray pngWithItxt(const QByteArray &packet)
    {
        const QByteArray itxt = QByteArray("XML:com.adobe.xmp\0\0\0\0\0", 22) + packet;
        return QByteArray("\x89PNG\r\n\x1a\n", 8) + pngChunk("IHDR", QByteArray(13, '\0')) + pngChunk("iTXt", itxt)
            + pngChunk("IDAT", QByteArray(4, '\0')) + pngChunk("IEND", QByteArray());
    }

private Q_SLOTS:
    void initTestCase()
    {
        // the person's per-file store of this test, never the account's
        qputenv("XDG_STATE_HOME", QFile::encodeName(m_dir.filePath(QStringLiteral("state"))));
        QVERIFY(m_dir.isValid());
    }

    // Plasma's own choice among a package's pictures, applied to each pair's view (half the pair's width)
    void pairAtAnySize_data()
    {
        QTest::addColumn<QStringList>("pairs");
        QTest::addColumn<QString>("picture");
        QTest::addColumn<QSize>("target");
        QTest::addColumn<QString>("expected");

        const QStringList one{QStringLiteral("7680x2160.pns")};
        const QStringList many{QStringLiteral("3840x1080.pns"), QStringLiteral("5120x1440.pns"), QStringLiteral("7680x2160.pns"),
                               QStringLiteral("2732x768.pns"), QStringLiteral("notasize.pns"), QStringLiteral("3841x1080.pns")};
        // the edition's packages ship one pair: every screen size finds it (before, only 3840x2160 pictures did)
        QTest::newRow("one pair, 1920x1080 picture") << one << QStringLiteral("images/1920x1080.png") << QSize(1920, 1080) << QStringLiteral("7680x2160.pns");
        QTest::newRow("one pair, 1280x720 picture") << one << QStringLiteral("images/1280x720.png") << QSize(1366, 768) << QStringLiteral("7680x2160.pns");
        QTest::newRow("one pair, dark picture") << one << QStringLiteral("images_dark/1920x1080.png") << QSize(1920, 1080) << QStringLiteral("7680x2160.pns");
        // several pairs: the view nearest the screen, larger before smaller, aspect first
        QTest::newRow("many, full HD screen") << many << QStringLiteral("images/1920x1080.png") << QSize(1920, 1080) << QStringLiteral("3840x1080.pns");
        QTest::newRow("many, 1366x768 screen") << many << QStringLiteral("images/1366x768.png") << QSize(1366, 768) << QStringLiteral("2732x768.pns");
        QTest::newRow("many, 2560x1440 screen") << many << QStringLiteral("images/2560x1440.png") << QSize(2560, 1440) << QStringLiteral("5120x1440.pns");
        QTest::newRow("many, 4K screen") << many << QStringLiteral("images/3840x2160.png") << QSize(3840, 2160) << QStringLiteral("7680x2160.pns");
        QTest::newRow("many, no size given") << many << QStringLiteral("images/1920x1080.png") << QSize() << QStringLiteral("3840x1080.pns");
        QTest::newRow("no pair") << QStringList() << QStringLiteral("images/1920x1080.png") << QSize(1920, 1080) << QString();
        QTest::newRow("not in a package") << one << QStringLiteral("loose/1920x1080.png") << QSize(1920, 1080) << QString();
    }
    void pairAtAnySize()
    {
        QFETCH(QStringList, pairs);
        QFETCH(QString, picture);
        QFETCH(QSize, target);
        QFETCH(QString, expected);
        const QString package = QStringLiteral("pkg-%1").arg(QTest::currentDataTag()).replace(QLatin1Char(' '), QLatin1Char('-')).remove(QLatin1Char(','));
        for (const QString &pair : pairs) {
            touch(package + QStringLiteral("/contents/stereo/") + pair);
        }
        const QString flat = picture.startsWith(QLatin1String("loose/")) ? touch(package + QLatin1Char('/') + picture)
                                                                         : touch(package + QStringLiteral("/contents/") + picture);
        const QString found = StereoFilesCore::pairForPackagePicture(flat, target);
        QCOMPARE(found, expected.isEmpty() ? QString() : m_dir.filePath(package + QStringLiteral("/contents/stereo/") + expected));
    }

    void varietyMark_data()
    {
        QTest::addColumn<QByteArray>("data");
        QTest::addColumn<QByteArray>("sidecar");
        QTest::addColumn<QString>("word");
        QTest::addColumn<QString>("from");

        const QString attribute = QStringLiteral("<rdf:Description rdf:about=\"\" xmlns:variety=\"https://launchpad.net/variety/\" variety:stereo=\"%1\"/>");
        const QString element = QStringLiteral("<rdf:Description rdf:about=\"\" xmlns:v=\"https://launchpad.net/variety/\"><v:stereo>%1</v:stereo></rdf:Description>");
        const QString other = QStringLiteral("<rdf:Description rdf:about=\"\" xmlns:o=\"https://example.org/other/\" o:stereo=\"sideBySideLeftFirst\"/>");
        QTest::newRow("JPEG, attribute") << jpegWithApp1(xmp(attribute.arg(QStringLiteral("sideBySideRightFirst")))) << QByteArray()
                                         << QStringLiteral("sideBySideRightFirst") << QStringLiteral("xmp");
        QTest::newRow("JPEG, element") << jpegWithApp1(xmp(element.arg(QStringLiteral("topBottomLeftFirst")))) << QByteArray()
                                       << QStringLiteral("topBottomLeftFirst") << QStringLiteral("xmp");
        QTest::newRow("PNG, iTXt") << pngWithItxt(xmp(attribute.arg(QStringLiteral("sideBySideLeftFirst")))) << QByteArray()
                                   << QStringLiteral("sideBySideLeftFirst") << QStringLiteral("xmp");
        // the file's own word wins over a sidecar (Variety writes the sidecar only when it cannot write into the file)
        QTest::newRow("JPEG and sidecar") << jpegWithApp1(xmp(attribute.arg(QStringLiteral("sideBySideRightFirst"))))
                                          << QByteArray("{\"stereo\": \"sideBySideLeftFirst\"}") << QStringLiteral("sideBySideRightFirst")
                                          << QStringLiteral("xmp");
        QTest::newRow("sidecar only") << jpegWithApp1(QByteArray()) << QByteArray("{\"headline\": \"x\", \"stereo\": \"sideBySideRightFirst\"}")
                                      << QStringLiteral("sideBySideRightFirst") << QStringLiteral("sidecar");
        QTest::newRow("another namespace") << jpegWithApp1(xmp(other)) << QByteArray() << QString() << QString();
        QTest::newRow("no metadata") << QByteArray("\xff\xd8\xff\xd9", 4) << QByteArray() << QString() << QString();
        QTest::newRow("sidecar without stereo") << QByteArray("\xff\xd8\xff\xd9", 4) << QByteArray("{\"headline\": \"x\"}") << QString() << QString();
        QTest::newRow("broken sidecar") << QByteArray("\xff\xd8\xff\xd9", 4) << QByteArray("{not json") << QString() << QString();
    }
    void varietyMark()
    {
        QFETCH(QByteArray, data);
        QFETCH(QByteArray, sidecar);
        QFETCH(QString, word);
        QFETCH(QString, from);
        const QString name = QStringLiteral("marks/%1.jpg").arg(QString::fromLatin1(QTest::currentDataTag()).replace(QLatin1Char(' '), QLatin1Char('-')).remove(QLatin1Char(',')));
        const QString file = touch(name, data);
        if (!sidecar.isEmpty()) {
            touch(name + QStringLiteral(".metadata.json"), sidecar);
        }
        const StereoFilesCore::VarietyMark mark = StereoFilesCore::varietyMark(file);
        QCOMPARE(mark.word, word);
        QCOMPARE(mark.from, from);
    }

    // Stereo Variety's "mono" says a picture of a flat source is flat; the person's per-file choice is applied over it
    void varietySaysFlat()
    {
        const QString attribute = QStringLiteral("<rdf:Description rdf:about=\"\" xmlns:variety=\"https://launchpad.net/variety/\" variety:stereo=\"%1\"/>");
        const QString mono = touch(QStringLiteral("flat/mono.jpg"), jpegWithApp1(xmp(attribute.arg(QStringLiteral("mono")))));
        QVERIFY(StereoFilesCore::varietySaysFlat(mono));
        const QString sidecar = touch(QStringLiteral("flat/sidecar.jpg"), jpegWithApp1(QByteArray()));
        touch(QStringLiteral("flat/sidecar.jpg.metadata.json"), QByteArray("{\"stereo\": \"mono\"}"));
        QVERIFY(StereoFilesCore::varietySaysFlat(sidecar));
        const QString pair = touch(QStringLiteral("flat/pair.jpg"), jpegWithApp1(xmp(attribute.arg(QStringLiteral("sideBySideLeftFirst")))));
        QVERIFY(!StereoFilesCore::varietySaysFlat(pair));
        const QString none = touch(QStringLiteral("flat/none.jpg"), QByteArray("\xff\xd8\xff\xd9", 4));
        QVERIFY(!StereoFilesCore::varietySaysFlat(none));
        struct stereo_policy_file_choice choice{};
        choice.layout = STEREO_POLICY_LAYOUT_SIDE_BY_SIDE;
        QCOMPARE(stereo_policy_set_file_choice(QFile::encodeName(mono).constData(), &choice), 0);
        QVERIFY(!StereoFilesCore::varietySaysFlat(mono));
    }

    // The settings name a picture as a file:// URL or a path, and a script may write either
    void samePicture()
    {
        const QString file = touch(QStringLiteral("same/a wide picture.jpg"), QByteArray("\xff\xd8\xff\xd9", 4));
        // a URL with its spaces encoded (as a script may write it) and as Qt shows it
        const QString url = QString::fromUtf8(QUrl::fromLocalFile(file).toEncoded());
        QVERIFY(url.contains(QLatin1String("%20")));
        QVERIFY(StereoFilesCore::samePicture(url, file));
        QVERIFY(StereoFilesCore::samePicture(QUrl::fromLocalFile(file).toString(), url));
        QVERIFY(StereoFilesCore::samePicture(file, QStringLiteral("file://") + file));
        // through a link to its folder
        QVERIFY(QFile::link(m_dir.filePath(QStringLiteral("same")), m_dir.filePath(QStringLiteral("linked"))));
        QVERIFY(StereoFilesCore::samePicture(m_dir.filePath(QStringLiteral("linked/a wide picture.jpg")), url));
        const QString other = touch(QStringLiteral("same/another.jpg"), QByteArray("\xff\xd8\xff\xd9", 4));
        QVERIFY(!StereoFilesCore::samePicture(url, other));
        QVERIFY(!StereoFilesCore::samePicture(QString(), file));
        QVERIFY(!StereoFilesCore::samePicture(QString(), QString()));
        QVERIFY(!StereoFilesCore::samePicture(QStringLiteral("image://package/whatever"), QStringLiteral("image://package/whatever")));
    }

    // "Enable 3D" for one picture: the move's hold for the picture it kept, the person's own switch for every picture
    void enable3DFor()
    {
        const QString kept = touch(QStringLiteral("hold/ultrawide.jpg"), QByteArray("\xff\xd8\xff\xd9", 4));
        const QString later = touch(QStringLiteral("hold/pair-set-later.pns"), QByteArray("\x89PNG", 4));
        const QString keptUrl = QUrl::fromLocalFile(kept).toString();
        // while the wallpaper is the picture the move kept, it is shown as the file is
        QVERIFY(!StereoFilesCore::enable3DFor(true, keptUrl, kept));
        // any other picture (the person's, Variety's, a slideshow's) has 3D again, nobody ticking anything
        QVERIFY(StereoFilesCore::enable3DFor(true, keptUrl, QUrl::fromLocalFile(later).toString()));
        // the person's own untick holds for every picture
        QVERIFY(!StereoFilesCore::enable3DFor(false, QString(), later));
        QVERIFY(!StereoFilesCore::enable3DFor(false, QString(), kept));
        // nothing kept: the switch alone
        QVERIFY(StereoFilesCore::enable3DFor(true, QString(), kept));
    }
};

QTEST_GUILESS_MAIN(StereoFilesTest)
#include "stereofilestest.moc"
