#ifndef QFSTREAM_H
#define QFSTREAM_H

#include <QString>
#include <QFile>
#include <QByteArray>
#include <sstream>
#include <string>

// Drop-in replacements for std::ifstream/std::ofstream that do the actual file
// access through QFile.
//
// std::fstream with a narrow file name (QString::toStdString(), UTF-8) cannot
// open paths containing non-ASCII characters (e.g. Norwegian æ, ø, å) on
// Windows, because the name is interpreted in the ANSI code page. QFile handles
// Unicode file names correctly on every platform.
//
// The files are opened in text mode, matching the default behaviour of
// std::fstream (CRLF <-> LF translation on Windows).

// Reads the whole file on open() and provides it as an input stream
class QIfstream : public std::istringstream
{
public:
    QIfstream() = default;
    explicit QIfstream(const QString &filename) { open(filename); }

    void open(const QString &filename)
    {
        QFile f(filename);
        if(!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            opened = false;
            setstate(std::ios::failbit);
            return;
        }
        QByteArray data = f.readAll();
        f.close();
        str(std::string(data.constData(), data.size()));
        clear();
        opened = true;
    }
    // filename as UTF-8 encoded string
    void open(const std::string &filename) { open(QString::fromStdString(filename)); }
    void open(const char *filename) { open(QString::fromUtf8(filename)); }

    bool is_open() const { return opened; }
    void close() { opened = false; }

private:
    bool opened = false;
};

// Collects everything written to the stream and writes it to the file on close()
// (or when the object is destroyed)
class QOfstream : public std::ostringstream
{
public:
    QOfstream() = default;
    explicit QOfstream(const QString &filename) { open(filename); }
    ~QOfstream() { close(); }

    void open(const QString &filename)
    {
        // create/truncate the file right away so errors are detected at open()
        file.setFileName(filename);
        if(!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            setstate(std::ios::failbit);
            return;
        }
        str("");
        clear();
    }
    void open(const std::string &filename) { open(QString::fromStdString(filename)); }
    void open(const char *filename) { open(QString::fromUtf8(filename)); }

    bool is_open() const { return file.isOpen(); }
    void close()
    {
        if(!file.isOpen()) {
            return;
        }
        flush();
        std::string data = str();
        if(file.write(data.data(), data.size()) != (qint64) data.size()) {
            setstate(std::ios::badbit);
        }
        file.close();
        str("");
    }

private:
    QFile file;
};

#endif // QFSTREAM_H
