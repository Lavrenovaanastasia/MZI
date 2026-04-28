#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <cstdint>
#include <vector>
#include <sstream>
#include <iomanip>

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void loadFile();
    void computeHash();

private:
    QTextEdit *inputText;
    QLabel *resultLabel;
    QPushButton *loadFileBtn;
    QPushButton *computeBtn;
    QComboBox *algoCombo;
    QByteArray inputData;

    // Хэш-алгоритмы
    std::string bytesToHex(const uint8_t* bytes, size_t len);
    void computeSHA1(const uint8_t* message, size_t len, uint8_t* hash);
    void computeStreebog(const uint8_t* message, size_t len, uint8_t* hash, int bits);
};

#endif // MAINWINDOW_H
