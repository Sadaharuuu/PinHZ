#ifndef FORMTEXTENCODING_H
#define FORMTEXTENCODING_H
#include <QWidget>
#include <QStringList>
namespace Ui {
class FormTextEncoding;
}
class FormTextEncoding : public QWidget {
    Q_OBJECT
public:
    explicit FormTextEncoding(QWidget *parent = nullptr);
    ~FormTextEncoding();
private:
    Ui::FormTextEncoding *ui;
    QStringList m_files;
    void convertNext();
    int m_index = 0;
    int m_success = 0;
    bool m_running = false;
};
#endif
