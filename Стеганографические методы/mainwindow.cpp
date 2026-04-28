#include "mainwindow.h"
#include "ui_mainwindow.h"


// -------------------- JPEG таблицы --------------------
const int MainWindow::zigzagOrder[64] = {
    0,1,5,6,14,15,27,28,
    2,4,7,13,16,26,29,42,
    3,8,12,17,25,30,41,43,
    9,11,18,24,31,40,44,53,
    10,19,23,32,39,45,52,54,
    20,22,33,38,46,51,55,60,
    21,34,37,47,50,56,59,61,
    35,36,48,49,57,58,62,63
};

const int MainWindow::zigzagPos[64] = {
    0, 1, 8, 16, 9, 2, 3, 10,
    17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63
};
//Y
const int MainWindow::lum_quant[64] = {
    16,11,10,16,24,40,51,61, 12,12,14,19,26,58,60,55,
    14,13,16,24,40,57,69,56, 14,17,22,29,51,87,80,62,
    18,22,37,56,68,109,103,77,24,35,55,64,81,104,113,92,
    49,64,78,87,103,121,120,101,72,92,95,98,112,100,103,99
};
//Cb, Cr
const int MainWindow::chrom_quant[64] = {
    17,18,24,47,99,99,99,99, 18,21,26,66,99,99,99,99,
    24,26,56,99,99,99,99,99, 47,66,99,99,99,99,99,99,
    99,99,99,99,99,99,99,99, 99,99,99,99,99,99,99,99,
    99,99,99,99,99,99,99,99, 99,99,99,99,99,99,99,99
};
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setupUI();
    srand(static_cast<unsigned>(time(nullptr)));
}

MainWindow::~MainWindow() { delete ui; }

void MainWindow::setupUI()
{
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *main = new QVBoxLayout(central);

    QLabel *title = new QLabel(QString::fromUtf8("Стеганография PM1"));
    title->setAlignment(Qt::AlignCenter);
    main->addWidget(title);

    imageLabel = new QLabel();
    imageLabel->setFrameShape(QFrame::Box);
    imageLabel->setText(QString::fromUtf8("Здесь появится изображение"));
    imageLabel->setAlignment(Qt::AlignCenter);
    imageLabel->setMinimumSize(400, 400);
    main->addWidget(imageLabel);

    QHBoxLayout *btn1 = new QHBoxLayout();
    loadImageButton = new QPushButton(QString::fromUtf8("Загрузить JPEG"));
    saveImageButton = new QPushButton(QString::fromUtf8("Сохранить"));
    btn1->addWidget(loadImageButton);
    btn1->addWidget(saveImageButton);
    main->addLayout(btn1);

    QGroupBox *modeGroup = new QGroupBox("Режим работы");
    radioPng = new QRadioButton("1. Сохранять как PNG (без потерь)");
    radioRobust = new QRadioButton("2. Устойчивая стеганография (работает с JPEG)");
    radioBin = new QRadioButton("3. Сохранять DCT-блоки в .bin");
    radioPng->setChecked(true);

    QVBoxLayout *modeLayout = new QVBoxLayout;
    modeLayout->addWidget(radioPng);
    modeLayout->addWidget(radioRobust);
    modeLayout->addWidget(radioBin);
    modeGroup->setLayout(modeLayout);
    main->addWidget(modeGroup);

    messageTextEdit = new QTextEdit();
    messageTextEdit->setPlaceholderText(QString::fromUtf8("Введите сообщение или здесь появится извлечённое..."));
    main->addWidget(messageTextEdit);

    QHBoxLayout *btn2 = new QHBoxLayout();
    hideMessageButton = new QPushButton(QString::fromUtf8("Скрыть"));
    extractMessageButton = new QPushButton(QString::fromUtf8("Извлечь"));
    btn2->addWidget(hideMessageButton);
    btn2->addWidget(extractMessageButton);
    main->addLayout(btn2);

    connect(loadImageButton, &QPushButton::clicked, this, &MainWindow::on_loadImageButton_clicked);
    connect(saveImageButton, &QPushButton::clicked, this, &MainWindow::on_saveImageButton_clicked);
    connect(hideMessageButton, &QPushButton::clicked, this, &MainWindow::on_hideMessageButton_clicked);
    connect(extractMessageButton, &QPushButton::clicked, this, &MainWindow::on_extractMessageButton_clicked);
}

// =================== ДКП ===================
void MainWindow::applyDCT(std::vector<std::vector<double>> &b) {
    std::vector<std::vector<double>> out(8, std::vector<double>(8));
    for (int u = 0; u < 8; ++u) for (int v = 0; v < 8; ++v) {
            double sum = 0, cu = (u == 0) ? 1.0/sqrt(2) : 1.0, cv = (v == 0) ? 1.0/sqrt(2) : 1.0;
            for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j)
                    sum += (b[i][j] - 128) * cos((2*i+1)*u*M_PI/16) * cos((2*j+1)*v*M_PI/16);
            out[u][v] = 0.25 * cu * cv * sum;
        }
    b = out;
}

void MainWindow::applyIDCT(std::vector<std::vector<double>> &b) {
    std::vector<std::vector<double>> out(8, std::vector<double>(8));
    for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) {
            double sum = 0;
            for (int u = 0; u < 8; ++u) for (int v = 0; v < 8; ++v) {
                    double cu = (u == 0) ? 1.0/sqrt(2) : 1.0, cv = (v == 0) ? 1.0/sqrt(2) : 1.0;
                    sum += cu * cv * b[u][v] * cos((2*i+1)*u*M_PI/16) * cos((2*j+1)*v*M_PI/16);
                }
            out[i][j] = 0.25 * sum + 128;
        }
    b = out;
}

void MainWindow::quantizeBlock(std::vector<std::vector<double>> &b, bool lum) {
    const int *tbl = lum ? lum_quant : chrom_quant;
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 8; ++j)
            b[i][j] = round(b[i][j] / tbl[i*8+j]);
}

void MainWindow::dequantizeBlock(std::vector<std::vector<double>> &b, bool lum) {
    const int *tbl = lum ? lum_quant : chrom_quant;
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 8; ++j)
            b[i][j] *= tbl[i*8+j];
}

// =================== Vi / Wi ===================
int MainWindow::calculateVi(const std::vector<std::vector<double>> &b) {
    int cnt = 0;
    for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j)
            if ((i || j) && b[i][j] != 0) ++cnt;
    return cnt;
}

int MainWindow::getFrequencyWeight(int zigIdx) {
    if (zigIdx <= 6) return 0;
    if (zigIdx <= 30) return 1;
    if (zigIdx <= 40) return 2;
    return 3;
}

int MainWindow::calculateWi(const std::vector<std::vector<double>> &b) {
    int w = 0;
    for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) {
            if (i == 0 && j == 0) continue;
            if (b[i][j] == 0) continue;
            int idx = i*8 + j;
            int zig = zigzagOrder[idx];
            if (zig >= 1) w += getFrequencyWeight(zig);
        }
    return w;
}

// =================== Преобразование ===================
std::vector<MainWindow::DCTBlock> MainWindow::imageToDCTBlocks(const QImage &img) {
    int w = img.width(), h = img.height();
    QImage rgb = img.convertToFormat(QImage::Format_RGB32);
    std::vector<DCTBlock> blocks;

    for (int by = 0; by < h; by += 8) for (int bx = 0; bx < w; bx += 8)
            for (int ch = 0; ch < 3; ++ch) {
                DCTBlock blk; blk.x = bx; blk.y = by; blk.channel = ch;
                blk.coefficients.assign(8, std::vector<double>(8, 0));
                for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) {
                        int px = bx + j, py = by + i;
                        if (px >= w || py >= h) continue;
                        QRgb p = rgb.pixel(px, py);
                        double v = 0;
                        if (ch == 0) v = 0.299*qRed(p) + 0.587*qGreen(p) + 0.114*qBlue(p);
                        else if (ch == 1) v = 128 - 0.168736*qRed(p) - 0.331264*qGreen(p) + 0.5*qBlue(p);
                        else v = 128 + 0.5*qRed(p) - 0.418688*qGreen(p) - 0.081312*qBlue(p);
                        blk.coefficients[i][j] = v;
                    }
                applyDCT(blk.coefficients);
                quantizeBlock(blk.coefficients, ch == 0);
                blk.Vi = calculateVi(blk.coefficients);
                blk.Wi = calculateWi(blk.coefficients);
                blocks.push_back(blk);
            }
    return blocks;
}

QImage MainWindow::dctBlocksToImage(const std::vector<DCTBlock> &blocks, int width, int height) {
    QImage out(width, height, QImage::Format_RGB32);
    std::vector<std::vector<double>> Y(height, std::vector<double>(width, 0));
    std::vector<std::vector<double>> Cb(height, std::vector<double>(width, 0));
    std::vector<std::vector<double>> Cr(height, std::vector<double>(width, 0));

    for (const auto &blk : blocks) {
        auto tmp = blk.coefficients;
        dequantizeBlock(tmp, blk.channel == 0);
        applyIDCT(tmp);
        for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) {
                int px = blk.x + j, py = blk.y + i;
                if (px >= width || py >= height) continue;
                if (blk.channel == 0) Y[py][px] = tmp[i][j];
                if (blk.channel == 1) Cb[py][px] = tmp[i][j];
                if (blk.channel == 2) Cr[py][px] = tmp[i][j];
            }
    }

    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
            double yy = Y[y][x], cb = Cb[y][x] - 128, cr = Cr[y][x] - 128;
            int r = qBound(0, int(yy + 1.402*cr), 255);
            int g = qBound(0, int(yy - 0.344136*cb - 0.714136*cr), 255);
            int b = qBound(0, int(yy + 1.772*cb), 255);
            out.setPixel(x, y, qRgb(r, g, b));
        }
    return out;
}

// =================== Встраивание: PNG-режим (PM1) ===================
void MainWindow::embedPngMode(std::vector<DCTBlock> &blocks, const QString &msg) {
    QByteArray ba = msg.toUtf8();
    std::string s = ba.toStdString();

    std::vector<size_t> order(blocks.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&blocks](size_t a, size_t b) {
        if (blocks[a].Vi != blocks[b].Vi) return blocks[a].Vi > blocks[b].Vi;
        if (blocks[a].Wi != blocks[b].Wi) return blocks[a].Wi > blocks[b].Wi;
        return a < b;
    });

    std::vector<std::pair<size_t, std::pair<int,int>>> path;
    for (int zig = 63; zig >= 1; --zig) {
        int pos = zigzagPos[zig];
        int i = pos / 8, j = pos % 8;
        for (size_t idx : order)
            if (blocks[idx].coefficients[i][j] != 0)
                path.emplace_back(idx, std::make_pair(i, j));
    }

    uint32_t len = static_cast<uint32_t>(s.size());
    boost::dynamic_bitset<> bits(32 + len * 8);
    for (int i = 0; i < 32; ++i)
        bits[bits.size() - 1 - i] = (len >> i) & 1;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        for (int b = 0; b < 8; ++b)
            bits[bits.size() - 1 - (32 + i * 8 + b)] = (c >> b) & 1;
    }

    if (path.size() < bits.size()) {
        QMessageBox::warning(this, "Ошибка", "Недостаточно коэффициентов");
        return;
    }

    for (size_t i = 0; i < bits.size(); ++i) {
        auto [bi, p] = path[i];
        double &c = blocks[bi].coefficients[p.first][p.second];
        int want = bits[bits.size() - 1 - i];
        int cur = static_cast<int>(c) & 1;
        if (cur == want) continue;
        if (c == 1.0) c = 2.0;
        else if (c == -1.0) c = -2.0;
        else if (c > 0) c += (want == 0) ? -1 : 1;
        else c += (want == 0) ? 1 : -1;
    }
}

// =================== Встраивание: PM1  ===================
void MainWindow::embedRobustMode(std::vector<DCTBlock> &blocks, const QString &msg) {
    QByteArray ba = msg.toUtf8();
    std::string s = ba.toStdString();

    std::vector<size_t> order(blocks.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&blocks](size_t a, size_t b) {
        if (blocks[a].Vi != blocks[b].Vi) return blocks[a].Vi > blocks[b].Vi;
        if (blocks[a].Wi != blocks[b].Wi) return blocks[a].Wi > blocks[b].Wi;
        return a < b;
    });

    std::vector<std::pair<size_t, std::pair<int,int>>> path;
    for (int zig = 63; zig >= 1; --zig) {
        int pos = zigzagPos[zig];
        int i = pos / 8, j = pos % 8;
        for (size_t idx : order)
            if (blocks[idx].coefficients[i][j] != 0)
                path.emplace_back(idx, std::make_pair(i, j));
    }

    uint32_t len = static_cast<uint32_t>(s.size());
    boost::dynamic_bitset<> bits(32 + len * 8);
    for (int i = 0; i < 32; ++i)
        bits[bits.size() - 1 - i] = (len >> i) & 1;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        for (int b = 0; b < 8; ++b)
            bits[bits.size() - 1 - (32 + i * 8 + b)] = (c >> b) & 1;
    }

    if (path.size() < bits.size()) {
        QMessageBox::warning(this, "Ошибка", "Недостаточно коэффициентов");
        return;
    }

    for (size_t i = 0; i < bits.size(); ++i) {
        auto [bi, p] = path[i];
        double &c = blocks[bi].coefficients[p.first][p.second];
        int want = bits[bits.size() - 1 - i] ? 1 : -1;
        if (c == 0) continue;
        if ((c > 0) != (want > 0)) {
            c = -c;
        }
    }
}

// =================== Встраивание: .bin ===================
void MainWindow::embedBinMode(const std::vector<DCTBlock> &blocks, const QString &fn) {
    QFile f(fn);
    if (!f.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть .bin");
        return;
    }
    QDataStream out(&f);
    out << static_cast<quint32>(blocks.size());
    for (const auto &b : blocks) {
        for (int i = 0; i < 8; ++i)
            for (int j = 0; j < 8; ++j)
                out << static_cast<float>(b.coefficients[i][j]);
        out << b.x << b.y << b.channel << b.Vi << b.Wi;
    }
    QMessageBox::information(this, "Готово", "DCT-блоки сохранены в .bin");
}

// =================== Извлечение: PNG ===================
QString MainWindow::extractPngOrRobust(const std::vector<DCTBlock> &blocks) {
    std::vector<size_t> order(blocks.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&blocks](size_t a, size_t b) {
        if (blocks[a].Vi != blocks[b].Vi) return blocks[a].Vi > blocks[b].Vi;
        if (blocks[a].Wi != blocks[b].Wi) return blocks[a].Wi > blocks[b].Wi;
        return a < b;
    });

    std::vector<std::pair<size_t, std::pair<int,int>>> path;
    for (int zig = 63; zig >= 1; --zig) {
        int pos = zigzagPos[zig];
        int i = pos / 8, j = pos % 8;
        for (size_t idx : order)
            if (blocks[idx].coefficients[i][j] != 0)
                path.emplace_back(idx, std::make_pair(i, j));
    }

    if (path.size() < 32) return "Недостаточно коэффициентов";

    boost::dynamic_bitset<> lenBits(32);
    for (int i = 0; i < 32; ++i) {
        auto [bi, p] = path[i];
        double c = blocks[bi].coefficients[p.first][p.second];
        lenBits[i] = (radioRobust->isChecked() ? (c > 0) : (static_cast<int>(c) & 1));
    }

    uint32_t len = 0;
    for (int b = 0; b < 32; ++b)
        len |= (lenBits[b] ? 1 : 0) << b;

    if (len == 0 || len > 1000000)
        return QString("Неверная длина: %1").arg(len);

    size_t need = len * 8 + 32;
    if (path.size() < need)
        return QString("Недостаточно данных (%1 < %2)").arg(path.size()).arg(need);

    boost::dynamic_bitset<> bits(len * 8);
    for (size_t i = 0; i < len * 8; ++i) {
        auto [bi, p] = path[i + 32];
        double c = blocks[bi].coefficients[p.first][p.second];
        bits[i] = (radioRobust->isChecked() ? (c > 0) : (static_cast<int>(c) & 1));
    }

    std::string out;
    out.reserve(len);
    for (size_t i = 0; i < len; ++i) {
        unsigned char c = 0;
        for (int b = 0; b < 8; ++b)
            c |= (bits[i * 8 + b] ? 1 : 0) << b;
        out.push_back(c);
    }

    return QString::fromUtf8(out.c_str(), len);
}

// =================== Извлечение: .bin ===================
QString MainWindow::extractBinMode(const QString &fn) {
    QFile f(fn);
    if (!f.open(QIODevice::ReadOnly)) return "Не удалось открыть .bin";
    QDataStream in(&f);
    quint32 size;
    in >> size;
    std::vector<DCTBlock> blocks(size);
    for (auto &b : blocks) {
        b.coefficients.resize(8, std::vector<double>(8));
        for (int i = 0; i < 8; ++i)
            for (int j = 0; j < 8; ++j) {
                float v; in >> v;
                b.coefficients[i][j] = v;
            }
        in >> b.x >> b.y >> b.channel >> b.Vi >> b.Wi;
    }
    return extractPngOrRobust(blocks);
}

// =================== Кнопки ===================
void MainWindow::on_loadImageButton_clicked() {
    QString fn = QFileDialog::getOpenFileName(this, "Открыть JPEG", "", "JPEG (*.jpg *.jpeg)");
    if (fn.isEmpty()) return;
    if (!originalImage.load(fn)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось загрузить");
        return;
    }
    processedImage = originalImage;
    imageLabel->setPixmap(QPixmap::fromImage(originalImage.scaled(400,400,Qt::KeepAspectRatio)));
}

void MainWindow::on_saveImageButton_clicked() {
    if (processedImage.isNull()) {
        QMessageBox::warning(this, "Ошибка", "Нет изображения");
        return;
    }

    if (radioPng->isChecked()) {
        QString fn = QFileDialog::getSaveFileName(this, "Сохранить PNG", "", "PNG (*.png)");
        if (!fn.isEmpty()) processedImage.save(fn, "PNG");
    }
    else if (radioRobust->isChecked()) {
        QString fn = QFileDialog::getSaveFileName(this, "Сохранить JPEG", "", "JPEG (*.jpg *.jpeg)");
        if (!fn.isEmpty()) processedImage.save(fn, "JPEG", 90);
    }
    else if (radioBin->isChecked()) {
        auto blocks = imageToDCTBlocks(processedImage);
        QString fn = QFileDialog::getSaveFileName(this, "Сохранить DCT", "", "BIN (*.bin)");
        if (!fn.isEmpty()) embedBinMode(blocks, fn);
    }
}

void MainWindow::on_hideMessageButton_clicked() {
    if (originalImage.isNull()) {
        QMessageBox::warning(this, "Ошибка", "Загрузите изображение");
        return;
    }
    QString msg = messageTextEdit->toPlainText();
    if (msg.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите сообщение");
        return;
    }

    auto blocks = imageToDCTBlocks(originalImage);
    if (radioPng->isChecked() || radioBin->isChecked())
        embedPngMode(blocks, msg);
    else
        embedRobustMode(blocks, msg);

    processedImage = dctBlocksToImage(blocks, originalImage.width(), originalImage.height());
    imageLabel->setPixmap(QPixmap::fromImage(processedImage.scaled(400,400,Qt::KeepAspectRatio)));
    QMessageBox::information(this, "Готово", "Сообщение скрыто");
}

void MainWindow::on_extractMessageButton_clicked() {
    QString txt;
    if (radioBin->isChecked()) {
        QString fn = QFileDialog::getOpenFileName(this, "Открыть .bin", "", "BIN (*.bin)");
        if (!fn.isEmpty()) txt = extractBinMode(fn);
    } else {
        if (processedImage.isNull()) {
            QMessageBox::warning(this, "Ошибка", "Загрузите изображение");
            return;
        }
        auto blocks = imageToDCTBlocks(processedImage);
        txt = extractPngOrRobust(blocks);
    }
    messageTextEdit->setPlainText(txt);
}
