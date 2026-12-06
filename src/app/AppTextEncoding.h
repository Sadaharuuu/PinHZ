#ifndef APPTEXTENCODING_H
#define APPTEXTENCODING_H
#include <QString>
namespace AppTextEncoding {
bool convertFile(const QString &path, const QByteArray &source, const QByteArray &target,
                 bool backup, QString &error);
}
#endif
