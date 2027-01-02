#include "touchstonetests.h"

#include <stdexcept>

using namespace std;

static bool same(complex<double> a, complex<double> b)
{
    return abs(a - b) < 1e-9;
}

Touchstone TouchstoneTests::importString(QString filename, QString content)
{
    auto path = dir.filePath(filename);
    QFile file(path);
    if(!file.open(QIODevice::WriteOnly) || file.write(content.toUtf8()) < 0) {
        throw runtime_error("Unable to create test file");
    }
    file.close();
    return Touchstone::fromFile(path.toStdString());
}

void TouchstoneTests::exportImport_data()
{
    QTest::addColumn<unsigned int>("ports");
    for(unsigned int i=1;i<=9;i++) {
        QTest::newRow(qPrintable(QString::number(i)+" port")) << i;
    }
}

void TouchstoneTests::exportImport()
{
    QFETCH(unsigned int, ports);
    auto t = Touchstone(ports);
    for(unsigned int i=0;i<3;i++) {
        Touchstone::Datapoint p;
        p.frequency = 1e9 * (i + 1);
        for(unsigned int j=0;j<ports*ports;j++) {
            p.S.push_back(complex<double>(0.01 * j, -0.1 * i));
        }
        t.AddDatapoint(p);
    }
    auto filename = dir.filePath("export.s"+QString::number(ports)+"p");
    t.toFile(filename);

    auto imported = Touchstone::fromFile(filename.toStdString());
    QCOMPARE(imported.ports(), ports);
    QCOMPARE(imported.points(), t.points());
    for(unsigned int i=0;i<t.points();i++) {
        QCOMPARE(imported.point(i).frequency, t.point(i).frequency);
        for(unsigned int j=0;j<ports*ports;j++) {
            QVERIFY(same(imported.point(i).S[j], t.point(i).S[j]));
        }
    }
}

void TouchstoneTests::noiseParameters_data()
{
    QTest::addColumn<QString>("noise");
    QTest::newRow("none") << "";
    QTest::newRow("below highest frequency") << "1 0.7 0.64 69 0.38\n4 2.7 0.46 -33 0.40\n";
    QTest::newRow("at highest frequency") << "! Noise parameters\n3 0.7 0.64 69 0.38\n";
}

void TouchstoneTests::noiseParameters()
{
    QFETCH(QString, noise);
    auto t = importString("transistor.s2p", "# GHz S RI R 50\n"
                                            "2 0.1 0.2 3.0 4.0 0.05 0.06 0.7 0.8\n"
                                            "3 0.2 0.3 2.0 3.0 0.06 0.07 0.8 0.9\n" + noise);
    QCOMPARE(t.points(), 2U);
    QCOMPARE(t.maxFreq(), 3e9);
    QVERIFY(same(t.point(1).S[0], complex<double>(0.2, 0.3)));
    QVERIFY(same(t.point(1).S[1], complex<double>(0.06, 0.07)));
    QVERIFY(same(t.point(1).S[2], complex<double>(2.0, 3.0)));
    QVERIFY(same(t.point(1).S[3], complex<double>(0.8, 0.9)));
}

void TouchstoneTests::incompleteLine()
{
    // five values but at a higher frequency, these are not noise parameters
    QVERIFY_EXCEPTION_THROWN(importString("incomplete.s2p", "# GHz S RI R 50\n"
                                                            "2 0.1 0.2 3.0 4.0 0.05 0.06 0.7 0.8\n"
                                                            "3 0.2 0.3 2.0 3.0\n"), runtime_error);
}

void TouchstoneTests::defaultFormat()
{
    // magnitude/angle is used if the option line does not specify a format
    auto t = importString("default.s1p", "#\n1 0.5 90\n");
    QCOMPARE(t.points(), 1U);
    QCOMPARE(t.point(0).frequency, 1e9);
    QVERIFY(same(t.point(0).S[0], complex<double>(0.0, 0.5)));
}

void TouchstoneTests::lineLength_data()
{
    QTest::addColumn<unsigned int>("ports");
    QTest::addColumn<unsigned int>("parametersPerLine");
    QTest::newRow("3 port, one row per line") << 3U << 3U;
    QTest::newRow("3 port, one datapoint per line") << 3U << 9U;
    QTest::newRow("4 port, one row per line") << 4U << 4U;
    QTest::newRow("4 port, one datapoint per line") << 4U << 16U;
    QTest::newRow("6 port, one row per line") << 6U << 6U;
}

void TouchstoneTests::lineLength()
{
    QFETCH(unsigned int, ports);
    QFETCH(unsigned int, parametersPerLine);
    QString content = "# MHz S RI R 50\n";
    for(unsigned int i=1;i<=3;i++) {
        content += QString::number(i);
        for(unsigned int j=0;j<ports*ports;j++) {
            content += " "+QString::number(0.01 * j)+" "+QString::number(-0.1 * i);
            if(j % parametersPerLine == parametersPerLine - 1) {
                content += "\n";
            }
        }
    }
    auto t = importString("lines.s"+QString::number(ports)+"p", content);
    QCOMPARE(t.points(), 3U);
    for(unsigned int i=1;i<=3;i++) {
        QCOMPARE(t.point(i-1).frequency, i * 1e6);
        for(unsigned int j=0;j<ports*ports;j++) {
            QVERIFY(same(t.point(i-1).S[j], complex<double>(0.01 * j, -0.1 * i)));
        }
    }
}

void TouchstoneTests::tooManyParameters()
{
    // one parameter is missing in the first datapoint, must not continue with values from the second one
    QVERIFY_EXCEPTION_THROWN(importString("missing.s3p", "# GHz S RI R 50\n"
                                                         "1 1 0 2 0 3 0 4 0 5 0 6 0 7 0 8 0\n"
                                                         "2 1 0 2 0 3 0 4 0 5 0 6 0 7 0 8 0 9 0\n"), runtime_error);
}
