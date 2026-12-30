#ifndef TOUCHSTONETESTS_H
#define TOUCHSTONETESTS_H

#include <QtTest>
#include <QTemporaryDir>

#include "touchstone.h"

class TouchstoneTests : public QObject
{
    Q_OBJECT
private slots:
    void exportImport_data();
    void exportImport();
    void noiseParameters_data();
    void noiseParameters();
    void incompleteLine();
    void defaultFormat();
    void lineLength_data();
    void lineLength();
    void tooManyParameters();

private:
    // writes the content to a file and imports it
    Touchstone importString(QString filename, QString content);

    QTemporaryDir dir;
};

#endif // TOUCHSTONETESTS_H
