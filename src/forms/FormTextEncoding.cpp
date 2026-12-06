#include "FormTextEncoding.h"
#include "AppTextEncoding.h"
#include "ui_FormTextEncoding.h"
#include <QDirIterator>
#include <QFileDialog>
#include <QTimer>

FormTextEncoding::FormTextEncoding(QWidget *parent)
    : QWidget(parent), ui(new Ui::FormTextEncoding) {
    ui->setupUi(this);
    const QStringList encodings = {"UTF-8", "UTF-8-BOM", "GB18030", "GBK", "Big5",
                                   "UTF-16LE", "UTF-16BE", "Windows-1252"};
    ui->combo_source->addItem("自动（BOM / 严格 UTF-8）", "Auto");
    for (const QString &encoding : encodings) {
        if (encoding != "UTF-8-BOM")
            ui->combo_source->addItem(encoding, encoding);
        ui->combo_target->addItem(encoding, encoding);
    }
    connect(ui->button_files, &QPushButton::clicked, this, [this] {
        const QStringList files = QFileDialog::getOpenFileNames(this, "选择文本文件");
        if (files.isEmpty())
            return;
        m_files = files;
        ui->edit_folder->clear();
        ui->label_status->setText(QString("已选择 %1 个文件").arg(files.size()));
    });
    connect(ui->button_folder, &QPushButton::clicked, this, [this] {
        const QString folder = QFileDialog::getExistingDirectory(this, "选择文件夹");
        if (!folder.isEmpty()) {
            ui->edit_folder->setText(folder);
            m_files.clear();
            ui->label_status->setText("已选择文件夹");
        }
    });
    connect(ui->button_start, &QPushButton::clicked, this, [this] {
        if (!ui->edit_folder->text().isEmpty()) {
            m_files.clear();
            const QStringList filters = ui->edit_filter->text().split(';', QString::SkipEmptyParts);
            QDirIterator it(ui->edit_folder->text(), filters,
                            QDir::Files | QDir::Hidden | QDir::NoSymLinks,
                            ui->check_recursive->isChecked() ? QDirIterator::Subdirectories
                                                             : QDirIterator::NoIteratorFlags);
            while (it.hasNext()) {
                const QString path = it.next();
                if (!path.endsWith(".bak", Qt::CaseInsensitive))
                    m_files.append(path);
            }
        }
        if (m_files.isEmpty()) {
            ui->label_status->setText("没有待转换文件");
            return;
        }
        m_index = m_success = 0;
        m_running = true;
        ui->plain_results->clear();
        ui->group_options->setEnabled(false);
        ui->button_start->setEnabled(false);
        ui->button_cancel->setEnabled(true);
        convertNext();
    });
    connect(ui->button_cancel, &QPushButton::clicked, this, [this] { m_running = false; });
}
FormTextEncoding::~FormTextEncoding() {
    delete ui;
}
void FormTextEncoding::convertNext() {
    if (!m_running || m_index >= m_files.size()) {
        m_running = false;
        ui->group_options->setEnabled(true);
        ui->button_start->setEnabled(true);
        ui->button_cancel->setEnabled(false);
        ui->label_status->setText(QString("已处理 %1/%2，成功 %3，失败 %4")
                                     .arg(m_index).arg(m_files.size()).arg(m_success)
                                     .arg(m_index - m_success));
        return;
    }
    const QString path = m_files[m_index++];
    QString error;
    const bool ok = AppTextEncoding::convertFile(
        path, ui->combo_source->currentData().toByteArray(),
        ui->combo_target->currentData().toByteArray(), ui->check_backup->isChecked(), error);
    if (ok)
        ++m_success;
    ui->plain_results->appendPlainText(path + (ok ? "：完成" : "：" + error));
    ui->label_status->setText(QString("正在处理 %1/%2").arg(m_index).arg(m_files.size()));
    QTimer::singleShot(0, this, &FormTextEncoding::convertNext);
}
