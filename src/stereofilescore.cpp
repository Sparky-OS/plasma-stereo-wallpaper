/*
    SPDX-FileCopyrightText: 2007 Paolo Capriotti <p.capriotti@gmail.com>
    SPDX-FileCopyrightText: 2022 Fushan Wen <qydwhotmail@gmail.com>
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "stereofilescore.h"

#include <QDir>
#include <QFileInfo>
#include <QUrl>

#include <stereo-policy/stereo-policy.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QXmlStreamReader>
#include <QtEndian>

#include <cmath>
#include <limits>


namespace
{
// distance() and resSize() are plasma-workspace's (wallpapers/image/plugin/finder/packagefinder.cpp, by Paolo Capriotti
// and Fushan Wen), so a pair is chosen exactly as the Image wallpaper chooses a package's picture.
double distance(const QSize &size, const QSize &desired)
{
    const double desiredAspectRatio = (desired.height() > 0) ? desired.width() / static_cast<double>(desired.height()) : 0;
    const double candidateAspectRatio = (size.height() > 0) ? size.width() / static_cast<double>(size.height()) : std::numeric_limits<double>::max();

    double delta = size.width() - desired.width();
    delta = delta >= 0.0 ? delta : -delta * 2; // Penalize for scaling up

    return std::abs(candidateAspectRatio - desiredAspectRatio) * 25000 + delta;
}

QSize resSize(QStringView str)
{
    const int index = str.indexOf(QLatin1Char('x'));

    if (index != -1) {
        return {str.left(index).toInt(), str.mid(index + 1).toInt()};
    }

    return {};
}

const QString varietyNamespace = QStringLiteral("https://launchpad.net/variety/");

QString stereoFromXmp(const QByteArray &packet)
{
    QXmlStreamReader xml(packet);
    while (!xml.atEnd()) {
        if (xml.readNext() != QXmlStreamReader::StartElement) {
            continue;
        }
        for (const QXmlStreamAttribute &attribute : xml.attributes()) {
            if (attribute.namespaceUri() == varietyNamespace && attribute.name() == QLatin1String("stereo")) {
                return attribute.value().toString().trimmed();
            }
        }
        if (xml.namespaceUri() == varietyNamespace && xml.name() == QLatin1String("stereo")) {
            return xml.readElementText(QXmlStreamReader::SkipChildElements).trimmed();
        }
    }
    return {};
}

// The XMP packet of a JPEG (APP1 "http://ns.adobe.com/xap/1.0/\0", Adobe XMP Specification Part 3, 1.1.3) or of a PNG
// (iTXt "XML:com.adobe.xmp", the same part, 1.1.5); exiv2, which Variety writes through, stores the PNG one uncompressed.
QByteArray xmpPacket(const QString &file)
{
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QByteArray data = f.read(8 * 1024 * 1024);
    static const QByteArray pngSignature("\x89PNG\r\n\x1a\n", 8);
    if (data.startsWith("\xff\xd8")) {
        static const QByteArray xap("http://ns.adobe.com/xap/1.0/", 29);
        qsizetype at = 2;
        while (at + 4 <= data.size() && uchar(data[at]) == 0xff) {
            const uchar marker = uchar(data[at + 1]);
            if (marker == 0xd8 || marker == 0x01 || (marker >= 0xd0 && marker <= 0xd7)) {
                at += 2;
                continue;
            }
            if (marker == 0xda || marker == 0xd9) {
                break;
            }
            const int length = qFromBigEndian<quint16>(data.constData() + at + 2);
            if (length < 2 || at + 2 + length > data.size()) {
                break;
            }
            const QByteArray payload = data.mid(at + 4, length - 2);
            if (marker == 0xe1 && payload.startsWith(xap)) {
                return payload.mid(xap.size());
            }
            at += 2 + length;
        }
    } else if (data.startsWith(pngSignature)) {
        qsizetype at = pngSignature.size();
        while (at + 8 <= data.size()) {
            const quint32 length = qFromBigEndian<quint32>(data.constData() + at);
            const QByteArray type = data.mid(at + 4, 4);
            if (at + 12 + qsizetype(length) > data.size() || type == "IDAT" || type == "IEND") {
                break;
            }
            if (type == "iTXt") {
                const QByteArray chunk = data.mid(at + 8, length);
                const qsizetype keywordEnd = chunk.indexOf('\0');
                if (keywordEnd > 0 && chunk.left(keywordEnd) == "XML:com.adobe.xmp" && keywordEnd + 2 < chunk.size()
                    && chunk[keywordEnd + 1] == '\0') {
                    // compression flag 0, method, then the language tag and the translated keyword, each ending in a zero
                    qsizetype text = chunk.indexOf('\0', keywordEnd + 3);
                    text = text < 0 ? -1 : chunk.indexOf('\0', text + 1);
                    if (text > 0) {
                        return chunk.mid(text + 1);
                    }
                }
            }
            at += 12 + length;
        }
    }
    return {};
}
}

QString StereoFilesCore::pairForPackagePicture(const QString &picture, const QSize &target)
{
    static const QRegularExpression packagePicture(QStringLiteral("^(.*)/contents/images(?:_dark)?/[^/]+$"));
    const QRegularExpressionMatch match = packagePicture.match(picture);
    if (!match.hasMatch()) {
        return {};
    }
    const QSize tSize = target.isEmpty() ? QSize(1920, 1080) : target;
    const QDir stereo(match.captured(1) + QStringLiteral("/contents/stereo"));
    QString preferred;
    double best = std::numeric_limits<double>::max();
    const QStringList pairs = stereo.entryList({QStringLiteral("*.pns")}, QDir::Files | QDir::Readable, QDir::Name);
    for (const QString &entry : pairs) {
        const QSize whole = resSize(QFileInfo(entry).baseName());
        // the name is the whole picture's size, two views side by side: each view is half of it
        if (whole.isEmpty() || whole.width() % 2) {
            continue;
        }
        const double dist = distance(QSize(whole.width() / 2, whole.height()), tSize);
        if (preferred.isEmpty() || dist < best) {
            preferred = entry;
            best = dist;
        }
    }
    return preferred.isEmpty() ? QString() : stereo.filePath(preferred);
}

StereoFilesCore::VarietyMark StereoFilesCore::varietyMark(const QString &file)
{
    const QString fromXmp = stereoFromXmp(xmpPacket(file));
    if (!fromXmp.isEmpty()) {
        return {fromXmp, QStringLiteral("xmp")};
    }
    QFile sidecar(file + QStringLiteral(".metadata.json"));
    if (sidecar.open(QIODevice::ReadOnly)) {
        const QJsonValue stereo = QJsonDocument::fromJson(sidecar.read(1024 * 1024)).object().value(QStringLiteral("stereo"));
        if (stereo.isString() && !stereo.toString().trimmed().isEmpty()) {
            return {stereo.toString().trimmed(), QStringLiteral("sidecar")};
        }
    }
    return {};
}

bool StereoFilesCore::varietySaysFlat(const QString &file)
{
    if (varietyMark(file).word != QLatin1String("mono")) {
        return false;
    }
    struct stereo_policy_file_choice choice{};
    return stereo_policy_file_choice(QFile::encodeName(file).constData(), &choice) != 1;
}

namespace
{
// The local file a setting names, its links followed where it exists; empty for anything else
QString localPicture(const QString &value)
{
    QString path;
    if (value.startsWith(QLatin1String("file:"))) {
        path = QUrl(value).toLocalFile();
    } else if (QDir::isAbsolutePath(value)) {
        path = value;
    }
    if (path.isEmpty()) {
        return {};
    }
    const QString canonical = QFileInfo(path).canonicalFilePath();
    return canonical.isEmpty() ? QDir::cleanPath(path) : canonical;
}
}

bool StereoFilesCore::samePicture(const QString &first, const QString &second)
{
    const QString a = localPicture(first);
    return !a.isEmpty() && a == localPicture(second);
}

bool StereoFilesCore::enable3DFor(bool enable3D, const QString &keepFlatPicture, const QString &picture)
{
    return enable3D && !samePicture(keepFlatPicture, picture);
}
