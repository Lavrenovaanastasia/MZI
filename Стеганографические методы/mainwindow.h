#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <boost/dynamic_bitset.hpp>
#include <QMainWindow>
#include <QImage>
#include <vector>
#include <QRadioButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QPixmap>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QRadioButton>
#include <QDebug>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <QFile>
#include <QDataStream>


QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_loadImageButton_clicked();
    void on_saveImageButton_clicked();
    void on_hideMessageButton_clicked();
    void on_extractMessageButton_clicked();

private:
    Ui::MainWindow *ui;
    QImage originalImage;
    QImage processedImage;

    class QLabel       *imageLabel;
    class QTextEdit    *messageTextEdit;
    class QPushButton  *loadImageButton;
    class QPushButton  *saveImageButton;
    class QPushButton  *hideMessageButton;
    class QPushButton  *extractMessageButton;


    QRadioButton *radioPng;
    QRadioButton *radioRobust;
    QRadioButton *radioBin;

    struct DCTBlock {
        std::vector<std::vector<double>> coefficients;
        int x, y;
        int channel;
        int Vi;
        int Wi;
    };

    static const int lum_quant[64];
    static const int chrom_quant[64];
    static const int zigzagOrder[64];
    static const int zigzagPos[64];

    std::vector<DCTBlock> imageToDCTBlocks(const QImage &img);
    QImage dctBlocksToImage(const std::vector<DCTBlock> &blocks, int width, int height);

    void applyDCT(std::vector<std::vector<double>> &b);
    void applyIDCT(std::vector<std::vector<double>> &b);
    void quantizeBlock(std::vector<std::vector<double>> &b, bool lum);
    void dequantizeBlock(std::vector<std::vector<double>> &b, bool lum);

    void embedPngMode(std::vector<DCTBlock> &blocks, const QString &message);
    void embedRobustMode(std::vector<DCTBlock> &blocks, const QString &message);
    void embedBinMode(const std::vector<DCTBlock> &blocks, const QString &fn);

    QString extractPngOrRobust(const std::vector<DCTBlock> &blocks);
    QString extractBinMode(const QString &fn);

    int calculateVi(const std::vector<std::vector<double>> &b);
    int calculateWi(const std::vector<std::vector<double>> &b);
    int getFrequencyWeight(int zigIdx);

    void setupUI();
};

#endif // MAINWINDOW_H
