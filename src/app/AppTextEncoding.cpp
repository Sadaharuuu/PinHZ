#include "AppTextEncoding.h"
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QTextCodec>

bool AppTextEncoding::convertFile(const QString &path, const QByteArray &source,
                                  const QByteArray &target, bool backup, QString &error) {
    error.clear();
    QFile file(path);
    if (QFileInfo(path).isSymLink()) {
        error = "跳过符号链接";
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    if (file.size() > 64 * 1024 * 1024) {
        error = "超过 64 MiB，已跳过";
        return false;
    }
    QByteArray bytes = file.readAll();
    if (file.error() != QFile::NoError) {
        error = file.errorString();
        return false;
    }
    file.close();
    QByteArray encoding = source;
    int bom = 0;
    if (bytes.startsWith(QByteArray::fromHex("0000feff")) ||
        bytes.startsWith(QByteArray::fromHex("fffe0000"))) {
        error = "暂不支持 UTF-32";
        return false;
    }
    QByteArray detected;
    if (bytes.startsWith(QByteArray::fromHex("efbbbf"))) {
        detected = "UTF-8";
        bom = 3;
    } else if (bytes.startsWith(QByteArray::fromHex("fffe"))) {
        detected = "UTF-16LE";
        bom = 2;
    } else if (bytes.startsWith(QByteArray::fromHex("feff"))) {
        detected = "UTF-16BE";
        bom = 2;
    }
    if (encoding == "Auto")
        encoding = detected.isEmpty() ? QByteArray("UTF-8") : detected;
    if (!detected.isEmpty() && detected != encoding) {
        error = "文件 BOM 与源编码不一致";
        return false;
    }
    QTextCodec *decoder = QTextCodec::codecForName(encoding);
    QTextCodec *encoder = QTextCodec::codecForName(target == "UTF-8-BOM" ? "UTF-8" : target);
    if (!decoder || !encoder) {
        error = "编码不可用";
        return false;
    }
    QTextCodec::ConverterState decodeState(QTextCodec::IgnoreHeader);
    const QString text = decoder->toUnicode(bytes.constData() + bom, bytes.size() - bom,
                                            &decodeState);
    if (decodeState.invalidChars || decodeState.remainingChars || text.contains(QChar(0))) {
        error = "源编码无效或疑似二进制文件；请选择正确源编码";
        return false;
    }
    QTextCodec::ConverterState encodeState(QTextCodec::IgnoreHeader);
    QByteArray output = encoder->fromUnicode(text.constData(), text.size(), &encodeState);
    if (encodeState.invalidChars || encodeState.remainingChars) {
        error = "目标编码无法表示部分字符";
        return false;
    }
    if (target == "UTF-8-BOM")
        output.prepend(QByteArray::fromHex("efbbbf"));
    else if (target == "UTF-16LE")
        output.prepend(QByteArray::fromHex("fffe"));
    else if (target == "UTF-16BE")
        output.prepend(QByteArray::fromHex("feff"));
    if (output == bytes)
        return true;
    if (backup && !QFile::copy(path, path + ".bak")) {
        error = "无法创建 .bak 备份（可能已存在），未修改文件";
        return false;
    }
    QSaveFile destination(path);
    if (!destination.open(QIODevice::WriteOnly) || destination.write(output) != output.size() ||
        !destination.commit()) {
        error = destination.errorString();
        return false;
    }
    return true;
}
