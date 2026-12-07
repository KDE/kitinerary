/*
    SPDX-FileCopyrightText: 2023 Volker Krause <vkrause@kde.org>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "testhelpers.h"

#include <../src/lib/plist/plistreader.cpp>

#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QObject>
#include <QTest>

using namespace KItinerary;

class PListReaderTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testPListReader()
    {
        const auto data = Test::readFile(QStringLiteral(SOURCE_DIR "/plist/apple-structured-data-train.plist"));
        PListReader reader(data);
        QVERIFY(reader.isValid());
        QCOMPARE(reader.objectCount(), 228);
        QCOMPARE(reader.rootObjectIndex(), 0);

        QCOMPARE(reader.objectType(0), PListObjectType::Dict);
        QCOMPARE(reader.objectType(1), PListObjectType::String);
        QCOMPARE(reader.object(1).toString(), QLatin1StringView("$version"));
        QCOMPARE(reader.objectType(5), PListObjectType::Int);
        QCOMPARE(reader.object(5).toInt(), 100000);
        QCOMPARE(reader.objectType(6), PListObjectType::String);
        QCOMPARE(reader.object(6).toString(),
                 QLatin1StringView("NSKeyedArchiver"));
    }

    void testUnpackKeyedArchive_data()
    {
        QTest::addColumn<QString>("inFile");
        QTest::addColumn<QString>("refFile");

        QDir dir(QStringLiteral(SOURCE_DIR "/plist"));
        const auto lst = dir.entryList(QStringList(QStringLiteral("*.plist")), QDir::Files | QDir::Readable | QDir::NoSymLinks);
        for (const auto &file : lst) {
            const QString refFile = dir.path() + QLatin1Char('/') + file.left(file.size() - 6) + QStringLiteral(".json");
            if (!QFile::exists(refFile)) {
                qDebug() << "reference file" << refFile << "does not exist, skipping test file" << file;
                continue;
            }
            QTest::newRow(file.toUtf8().constData()) << QString(dir.path() + QLatin1Char('/') +  file) << refFile;
        }
    }

    void testUnpackKeyedArchive()
    {
        QFETCH(QString, inFile);
        QFETCH(QString, refFile);

        const auto data = Test::readFile(inFile);
        QVERIFY(PListReader::maybePList(data));

        PListReader reader(data);
        QVERIFY(reader.isValid());
        const auto unpacked = reader.unpackKeyedArchive().toObject();

        const auto expected = QJsonDocument::fromJson(Test::readFile(refFile)).object();
        if (unpacked != expected) {
            Test::compareJson(refFile, unpacked, expected);
        }
        QCOMPARE(unpacked, expected);
    }

    void testCyclicReference()
    {
        // corrupt input with cyclic references
        const auto data = QByteArray::fromHex(
            "62706c6973743030" // "bplist00"
            "d301020304050d" // object 0: root dict {$archiver: 4, $objects: 5, $top: 13}
            "59246172636869766572" // object 1: "$archiver"
            "58246f626a65637473" // object 2: "$objects"
            "5424746f70" // object 3: "$top"
            "5f100f4e534b657965644172636869766572" // object 4: "NSKeyedArchiver"
            "af1013" // object 5: $objects array of 19 entries, ref k at position k
            "000102030405060708090a0b0c0d0e0f101112" // so uid k resolves to $objects[k]
            "8007" // object 6: uid 7
            "d208090a0b" // object 7: dict {$class: 10, NS.objects: 11}
            "5624636c617373" // object 8: "$class"
            "5a4e532e6f626a65637473" // object 9: "NS.objects"
            "800c" // object 10: uid 12
            "a106" // object 11: array [6] - references object 6 again (cycle)
            "d10e0f" // object 12: dict {$classes: 15}
            "d11011" // object 13: dict {root: 17}
            "5824636c6173736573" // object 14: "$classes"
            "a112" // object 15: array [18]
            "54726f6f74" // object 16: "root"
            "8007" // object 17: uid 7
            "574e534172726179" // object 18: "NSArray"
            "080f192227394f51565d686a6c6f727b7d8284" // offset table (offsetIntSize 1)
            "010100000000000000130000000000000000000000000000008c" // trailer: offsetIntSize=1, objectRefSize=1, 19 objects, root 0, offset table @ 140
        );
        QVERIFY(PListReader::maybePList(data));
        PListReader reader(data);
        const auto result = reader.unpackKeyedArchive();
        QVERIFY(result.isUndefined());
    }
};

QTEST_APPLESS_MAIN(PListReaderTest)

#include "plistreadertest.moc"
