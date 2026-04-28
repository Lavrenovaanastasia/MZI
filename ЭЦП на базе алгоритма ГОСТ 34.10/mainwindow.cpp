#include "mainwindow.h"
#include <QFile>
#include <QTextStream>
#include <random>
#include <cstring>
#include <sstream>
#include <iomanip>
#include <QDebug>
#include <algorithm>
#include <boost/multiprecision/cpp_int.hpp>

using namespace boost::multiprecision;

const uint8_t pi[256] = {
        252,238,221,17,207,110,49,22,251,196,250,218,35,197,4,77,
        233,119,240,219,147,46,153,186,23,54,241,187,20,205,95,193,
        249,24,101,90,226,92,239,33,129,28,60,66,139,1,142,79,
        5,132,2,174,227,106,143,160,6,11,237,152,127,212,211,31,
        235,52,44,81,234,200,72,171,242,42,104,162,253,58,206,204,
        181,112,14,86,8,12,118,18,191,114,19,71,156,183,93,135,
        21,161,150,41,16,123,154,199,243,145,120,111,157,158,178,177,
        50,117,25,61,255,53,138,126,109,84,198,128,195,189,13,87,
        223,245,36,169,62,168,67,201,215,121,214,246,124,34,185,3,
        224,15,236,222,122,148,176,188,220,232,40,80,78,51,10,74,
        167,151,96,115,30,0,98,68,26,184,56,130,100,159,38,65,
        173,69,70,146,39,94,85,47,140,163,165,125,105,213,149,59,
        7,88,179,64,134,172,29,247,48,55,107,228,136,217,231,137,
        225,27,131,73,76,63,248,254,141,83,170,144,202,216,133,97,
        32,113,103,164,45,43,9,91,203,155,37,208,190,229,108,82,
        89,166,116,210,230,244,180,192,209,102,175,194,57,75,99,182
    };

const uint8_t tau[64] = {
    0,8,16,24,32,40,48,56,1,9,17,25,33,41,49,57,
    2,10,18,26,34,42,50,58,3,11,19,27,35,43,51,59,
    4,12,20,28,36,44,52,60,5,13,21,29,37,45,53,61,
    6,14,22,30,38,46,54,62,7,15,23,31,39,47,55,63
 };

const uint64_t A_rows[64] = {
    0x8e20faa72ba0b470ULL,0x47107ddd9b505a38ULL,0xad08b0e0c3282d1cULL,0xd8045870ef14980eULL,
    0x6c022c38f90a4c07ULL,0x3601161cf205268dULL,0x1b8e0b0e798c13c8ULL,0x83478b07b2468764ULL,
    0xa011d380818e8f40ULL,0x5086e740ce47c920ULL,0x2843fd2067adea10ULL,0x14aff010bdd87508ULL,
    0x0ad97808d06cb404ULL,0x05e23c0468365a02ULL,0x8c711e02341b2d01ULL,0x46b60f011a83988eULL,
    0x90dab52a387ae76fULL,0x486dd4151c3dfdb9ULL,0x24b86a840e90f0d2ULL,0x125c354207487869ULL,
    0x092e94218d243cbaULL,0x8a174a9ec8121e5dULL,0x4585254f64090fa0ULL,0xaccc9ca9328a8950ULL,
    0x9d4df05d5f661451ULL,0xc0a878a0a1330aa6ULL,0x60543c50de970553ULL,0x302a1e286fc58ca7ULL,
    0x18150f14b9ec46ddULL,0x0c84890ad27623e0ULL,0x0642ca05693b9f70ULL,0x0321658cba93c138ULL,
    0x86275df09ce8aaa8ULL,0x439da0784e745554ULL,0xafc0503c273aa42aULL,0xd960281e9d1d5215ULL,
    0xe230140fc0802984ULL,0x71180a8960409a42ULL,0xb60c05ca30204d21ULL,0x5b068c651810a89eULL,
    0x456c34887a3805b9ULL,0xac361a443d1c8cd2ULL,0x561b0d22900e4669ULL,0x2b838811480723baULL,
    0x9bcf4486248d9f5dULL,0xc3e9224312c8c1a0ULL,0xeffa11af0964ee50ULL,0xf97d86d98a327728ULL,
    0xe4fa2054a80b329cULL,0x727d102a548b194eULL,0x39b008152acb8227ULL,0x9258048415eb419dULL,
    0x492c024284fbaec0ULL,0xaa16012142f35760ULL,0x550b8e9e21f7a530ULL,0xa48b474f9ef5dc18ULL,
    0x70a6a56e2440598eULL,0x3853dc371220a247ULL,0x1ca76e95091051adULL,0x0edd37c48a08a6d8ULL,
    0x07e095624504536cULL,0x8d70c431ac02a736ULL,0xc83862965601dd1bULL,0x641c314b2b8ee083ULL
};


const uint8_t C_const[12][64] = {
    {0xb1,0x08,0x5b,0xda,0x1e,0xca,0xda,0xe9,0xeb,0xcb,0x2f,0x81,0xc0,0x65,0x7c,0x1f,
     0x2f,0x6a,0x76,0x43,0x2e,0x45,0xd0,0x16,0x71,0x4e,0xb8,0x8d,0x75,0x85,0xc4,0xfc,
     0x4b,0x7c,0xe0,0x91,0x92,0x67,0x69,0x01,0xa2,0x42,0x2a,0x08,0xa4,0x60,0xd3,0x15,
     0x05,0x76,0x74,0x36,0xcc,0x74,0x4d,0x23,0xdd,0x80,0x65,0x59,0xf2,0xa6,0x45,0x07},

    {0x6f,0xa3,0xb5,0x8a,0xa9,0x9d,0x2f,0x1a,0x4f,0xe3,0x9d,0x46,0x0f,0x70,0xb5,0xd7,
     0xf3,0xfe,0xea,0x72,0x0a,0x23,0x2b,0x98,0x61,0xd5,0x5e,0x0f,0x16,0xb5,0x01,0x31,
     0x9a,0xb5,0x17,0x6b,0x12,0xd6,0x99,0x58,0x5c,0xb5,0x61,0xc2,0xdb,0x0a,0xa7,0xca,
     0x55,0xdd,0xa2,0x1b,0xd7,0xcb,0xcd,0x56,0xe6,0x79,0x04,0x70,0x21,0xb1,0x9b,0xb7},

    {0xf5,0x74,0xdc,0xac,0x2b,0xce,0x2f,0xc7,0x0a,0x39,0xfc,0x28,0x6a,0x3d,0x84,0x35,
     0x06,0xf1,0x5e,0x5f,0x52,0x9c,0x1f,0x8b,0xf2,0xea,0x75,0x14,0xb1,0x29,0x7b,0x7b,
     0xd3,0xe2,0x0f,0xe4,0x90,0x35,0x9e,0xb1,0xc1,0xc9,0x3a,0x37,0x60,0x62,0xdb,0x09,
     0xc2,0xb6,0xf4,0x43,0x86,0x7a,0xdb,0x31,0x99,0x1e,0x96,0xf5,0x0a,0xba,0x0a,0xb2},

    {0xef,0x1f,0xdf,0xb3,0xe8,0x15,0x66,0xd2,0xf9,0x48,0xe1,0xa0,0x5d,0x71,0xe4,0xdd,
     0x48,0x8e,0x85,0x7e,0x33,0x5c,0x3c,0x7d,0x9d,0x72,0x1c,0xad,0x68,0x5e,0x35,0x3f,
     0xa9,0xd7,0x2c,0x82,0xed,0x03,0xd6,0x75,0xd8,0xb7,0x13,0x33,0x93,0x52,0x03,0xbe,
     0x34,0x53,0xea,0xa1,0x93,0xe8,0x37,0xf1,0x22,0x0c,0xbe,0xbc,0x84,0xe3,0xd1,0x2e},

    {0x4b,0xea,0x6b,0xac,0xad,0x47,0x47,0x99,0x9a,0x3f,0x41,0x0c,0x6c,0xa9,0x23,0x63,
     0x7f,0x15,0x1c,0x1f,0x16,0x86,0x10,0x4a,0x35,0x9e,0x35,0xd7,0x80,0x0f,0xff,0xbd,
     0xbf,0xcd,0x17,0x47,0x25,0x3a,0xf5,0xa3,0xdf,0xff,0x00,0xb7,0x23,0x27,0x1a,0x16,
     0x7a,0x56,0xa2,0x7e,0xa9,0xea,0x63,0xf5,0x60,0x17,0x58,0xfd,0x7c,0x6c,0xfe,0x57},

    {0xae,0x4f,0xae,0xae,0x1d,0x3a,0xd3,0xd9,0x6f,0xa4,0xc3,0x3b,0x7a,0x30,0x39,0xc0,
     0x2d,0x66,0xc4,0xf9,0x51,0x42,0xa4,0x6c,0x18,0x7f,0x9a,0xb4,0x9a,0xf0,0x8e,0xc6,
     0xcf,0xfa,0xa6,0xb7,0x1c,0x9a,0xb7,0xb4,0x0a,0xf2,0x1f,0x66,0xc2,0xbe,0xc6,0xb6,
     0xbf,0x71,0xc5,0x72,0x36,0x90,0x4f,0x35,0xfa,0x68,0x40,0x7a,0x46,0x64,0x7d,0x6e},

    {0xf4,0xc7,0x0e,0x16,0xee,0xaa,0xc5,0xec,0x51,0xac,0x86,0xfe,0xbf,0x24,0x09,0x54,
     0x39,0x9e,0xc6,0xc7,0xe6,0xbf,0x87,0xc9,0xd3,0x47,0x3e,0x33,0x19,0x7a,0x93,0xc9,
     0x09,0x92,0xab,0xc5,0x2d,0x82,0x2c,0x37,0x06,0x47,0x69,0x83,0x28,0x4a,0x05,0x04,
     0x35,0x17,0x45,0x4c,0xa2,0x3c,0x4a,0xf3,0x88,0x86,0x56,0x4d,0x3a,0x14,0xd4,0x93},

    {0x9b,0x1f,0x5b,0x42,0x4d,0x93,0xc9,0xa7,0x03,0xe7,0xaa,0x02,0x0c,0x6e,0x41,0x41,
     0x4e,0xb7,0xf8,0x71,0x9c,0x36,0xde,0x1e,0x89,0xb4,0x44,0x3b,0x4d,0xdb,0xc4,0x9a,
     0xf4,0x89,0x2b,0xcb,0x92,0x9b,0x06,0x90,0x69,0xd1,0x8d,0x2b,0xd1,0xa5,0xc4,0x2f,
     0x36,0xac,0xc2,0x35,0x59,0x51,0xa8,0xd9,0xa4,0x7f,0x0d,0xd4,0xbf,0x02,0xe7,0x1e},

    {0x37,0x8f,0x5a,0x54,0x16,0x31,0x22,0x9b,0x94,0x4c,0x9a,0xd8,0xec,0x16,0x5f,0xde,
     0x3a,0x7d,0x3a,0x1b,0x25,0x89,0x42,0x24,0x3c,0xd9,0x55,0xb7,0xe0,0x0d,0x09,0x84,
     0x80,0x0a,0x44,0x0b,0xdb,0xb2,0xce,0xb1,0x7b,0x2b,0x8a,0x9a,0xa6,0x07,0x9c,0x54,
     0x0e,0x38,0xdc,0x92,0xcb,0x1f,0x2a,0x60,0x72,0x61,0x44,0x51,0x83,0x23,0x5a,0xdb},

    {0xab,0xbe,0xde,0xa6,0x80,0x05,0x6f,0x52,0x38,0x2a,0xe5,0x48,0xb2,0xe4,0xf3,0xf3,
     0x89,0x01,0x00,0x94,0xc1,0x08,0x68,0x87,0x0e,0xe1,0xe6,0x2a,0x0a,0xe5,0x61,0x5a,
     0x88,0x3a,0x19,0x63,0x29,0xf5,0xd8,0x1f,0x9b,0x65,0xd3,0x09,0x3f,0x68,0x2c,0x76,
     0x0a,0xfe,0x5c,0x7b,0xfb,0x1c,0x8c,0x26,0x75,0x1c,0xc0,0x3a,0x9c,0x90,0x02,0x4c},

    {0x7b,0xcd,0x9e,0xd0,0xef,0xc8,0x89,0xfb,0x30,0x02,0xc6,0xcd,0x63,0x5a,0xfe,0x94,
     0xd8,0xfa,0x6b,0xbb,0xeb,0xab,0x05,0x0e,0x72,0x6a,0xd8,0xb5,0x80,0x03,0x3d,0xa6,
     0xa2,0x1b,0xf0,0x5b,0x82,0x3f,0xe5,0x6a,0xe0,0x91,0xed,0x93,0x17,0x60,0x6f,0x48,
     0x89,0xcc,0x71,0x11,0x09,0x44,0xb8,0x39,0x87,0xe3,0x50,0x4a,0xb2,0x62,0x8f,0x00}
};

// ---------------- UI + constructor ----------------
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    QWidget *central = new QWidget(this);
    QVBoxLayout *main = new QVBoxLayout(central);

    inputText = new QTextEdit(this);
    inputText->setPlaceholderText("Введите текст для подписи или загрузите файл...");
    main->addWidget(inputText);

    QHBoxLayout *btnRow = new QHBoxLayout();
    loadFileBtn = new QPushButton("Загрузить файл", this);
    genKeysBtn = new QPushButton("Сгенерировать ключи", this);
    signBtn = new QPushButton("Подписать", this);
    verifyBtn = new QPushButton("Проверить", this);
    showHashBtn = new QPushButton("Показать хеш", this);
    btnRow->addWidget(loadFileBtn);
    btnRow->addWidget(genKeysBtn);
    btnRow->addWidget(signBtn);
    btnRow->addWidget(verifyBtn);
    btnRow->addWidget(showHashBtn);
    main->addLayout(btnRow);

    QHBoxLayout *saveLoadRow = new QHBoxLayout();
    saveKeysBtn = new QPushButton("Сохранить ключи", this);
    loadKeysBtn = new QPushButton("Загрузить ключи", this);
    saveSigBtn = new QPushButton("Сохранить подпись", this);
    loadSigBtn = new QPushButton("Загрузить подпись", this);

    hashAlgoCombo = new QComboBox(this);
    hashAlgoCombo->addItem("GOST 34.11-256");
    //hashAlgoCombo->addItem("GOST 34.11-512");

    saveLoadRow->addWidget(saveKeysBtn);
    saveLoadRow->addWidget(loadKeysBtn);
    saveLoadRow->addWidget(saveSigBtn);
    saveLoadRow->addWidget(loadSigBtn);
    saveLoadRow->addWidget(hashAlgoCombo);
    main->addLayout(saveLoadRow);

    main->addWidget(new QLabel("Хеш-значение:"));
    hashText = new QTextEdit();
    hashText->setReadOnly(true);
    hashText->setFixedHeight(60);
    hashText->setPlaceholderText("Хеш-значение появится здесь после нажатия 'Показать хеш'...");
    main->addWidget(hashText);

    QHBoxLayout *keysRow = new QHBoxLayout();
    privKeyText = new QTextEdit(); privKeyText->setReadOnly(true); privKeyText->setFixedHeight(60);
    pubKeyText = new QTextEdit(); pubKeyText->setReadOnly(true); pubKeyText->setFixedHeight(60);
    keysRow->addWidget(privKeyText);
    keysRow->addWidget(pubKeyText);
    main->addLayout(keysRow);

    signatureText = new QTextEdit(); signatureText->setReadOnly(true); signatureText->setFixedHeight(80);
    signatureText->setPlaceholderText("Подпись (hex) — 64 байта (r||s) для 256-битной ЭЦП");
    main->addWidget(signatureText);

    statusLabel = new QLabel("Готово");
    main->addWidget(statusLabel);

    setCentralWidget(central);
    resize(900, 800);
    setWindowTitle("ЛР6: ЭЦП ГОСТ 34.10-2018 ");

    connect(loadFileBtn, &QPushButton::clicked, this, &MainWindow::loadFile);
    connect(genKeysBtn, &QPushButton::clicked, this, &MainWindow::generateKeys);
    connect(signBtn, &QPushButton::clicked, this, &MainWindow::signMessage);
    connect(verifyBtn, &QPushButton::clicked, this, &MainWindow::verifySignature);
    connect(saveKeysBtn, &QPushButton::clicked, this, &MainWindow::saveKeysToFiles);
    connect(loadKeysBtn, &QPushButton::clicked, this, &MainWindow::loadKeysFromFiles);
    connect(saveSigBtn, &QPushButton::clicked, this, &MainWindow::saveSignatureToFile);
    connect(loadSigBtn, &QPushButton::clicked, this, &MainWindow::loadSignatureFromFile);
    connect(showHashBtn, &QPushButton::clicked, this, &MainWindow::showHash);


    initCurveParams();
}

// ------------ Инициализация параметров кривой ----------------
void MainWindow::initCurveParams() {
    // 3410-256-A
    p = cpp_int("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFD97");//модуль конечного поля
    a = cpp_int("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFD94");
    b = cpp_int("0x00000000000000000000000000000000000000000000000000000000000000a6");
    q = cpp_int("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF6C611070995AD10045841B09B761B893");//порядок подгруппы

    G.x = cpp_int("0x0000000000000000000000000000000000000000000000000000000000000001");
    G.y = cpp_int("0x8D91E471E0989CDA27DF505A453F2B7635294F2DDF23E3B122ACC99C9E9F1E14");
    G.inf = false;

    cpp_int y2 = mulMod(G.y, G.y, p);
    cpp_int x3 = mulMod(mulMod(G.x, G.x, p), G.x, p);
    cpp_int ax = mulMod(a, G.x, p);
    cpp_int right = addMod(addMod(x3, ax, p), b, p);

    qDebug() << "Проверка точки G:";
    qDebug() << "y²:" << QString::fromStdString(y2.str(0, std::ios::hex));
    qDebug() << "x³ + a*x + b:" << QString::fromStdString(right.str(0, std::ios::hex));

    if (y2 == right) {
        qDebug() << " Точка G корректна";
    } else {
        qDebug() << " ОШИБКА: точка G не лежит на кривой!";
        QMessageBox::critical(this, "Ошибка инициализации",
                              "Точка генератора не лежит на кривой. Проверьте параметры.");
        return;
    }

    priv_d = 0;
    pub_Q = {0, 0, true};
}
// ---------------- Арифметические функции ----------------
 // 15
cpp_int MainWindow::addMod(const cpp_int& x, const cpp_int& y, const cpp_int& m) {
    return (x + y) % m;
}
 //21
cpp_int MainWindow::subMod(const cpp_int& x, const cpp_int& y, const cpp_int& m) {
    cpp_int res = x - y;
    if (res < 0) res += m;
    return res % m;
}
 //15 20 21
cpp_int MainWindow::mulMod(const cpp_int& x, const cpp_int& y, const cpp_int& m) {
    return (x * y) % m;
}
 //14 23 x_C mod q
cpp_int MainWindow::mod(const cpp_int& x, const cpp_int& m) {
    cpp_int res = x % m;
    if (res < 0) res += m;
    return res;
}

int MainWindow::compare(const cpp_int& a, const cpp_int& b) {
    if (a > b) return 1;
    if (a < b) return -1;
    return 0;
}

bool MainWindow::isZero(const cpp_int& a) {
    return a == 0;
}
 //19
cpp_int MainWindow::modInv(const cpp_int& a, const cpp_int& m) {
    cpp_int mm = m;
    cpp_int aa = a;
    cpp_int x = 1, y = 0;

    if (mm == 1) return 0;

    while (aa > 1) {
        cpp_int q = aa / mm;
        cpp_int t = mm;
        mm = cpp_int(aa % mm);
        aa = t;
        t = y;
        y = x - q * y;
        x = t;
    }

    if (x < 0) x += m;

    return x;
}

// ---------------- Операции с точками эллиптической кривой ----------------
MainWindow::Point MainWindow::pointAdd(const Point &P, const Point &Q) {
    if (P.inf) return Q;
    if (Q.inf) return P;

    cpp_int x1 = P.x, y1 = P.y;
    cpp_int x2 = Q.x, y2 = Q.y;

    if (x1 == x2) {
        if (y1 == y2) {
            return pointDouble(P);
        } else {
            return {0, 0, true}; // P + (-P) = O
        }
    }

    cpp_int lambda_num = subMod(y2, y1, p);
    cpp_int lambda_den = subMod(x2, x1, p);
    cpp_int lambda_den_inv = modInv(lambda_den, p);
    cpp_int lambda = mulMod(lambda_num, lambda_den_inv, p);

    cpp_int x3 = subMod(subMod(mulMod(lambda, lambda, p), x1, p), x2, p);
    cpp_int y3 = subMod(mulMod(lambda, subMod(x1, x3, p), p), y1, p);

    return {x3, y3, false};
}
MainWindow::Point MainWindow::pointDouble(const Point &P) {
    if (P.inf || isZero(P.y)) {
        return {0, 0, true};
    }

    cpp_int x1 = P.x, y1 = P.y;

    // lambda = (3*x1² + a) / (2*y1)
    cpp_int numerator = addMod(mulMod(3, mulMod(x1, x1, p), p), a, p);
    cpp_int denominator = mulMod(2, y1, p);
    cpp_int denominator_inv = modInv(denominator, p);
    cpp_int lambda = mulMod(numerator, denominator_inv, p);

    cpp_int x3 = subMod(mulMod(lambda, lambda, p), mulMod(2, x1, p), p);
    cpp_int y3 = subMod(mulMod(lambda, subMod(x1, x3, p), p), y1, p);

    return {x3, y3, false};
}

MainWindow::Point MainWindow::scalarMul(const cpp_int& k, const Point &P) {
    if (isZero(k) || P.inf) {
        return {0, 0, true};
    }


    cpp_int y2 = mulMod(P.y, P.y, p);
    cpp_int x3 = mulMod(mulMod(P.x, P.x, p), P.x, p);
    cpp_int ax = mulMod(a, P.x, p);
    cpp_int right = addMod(addMod(x3, ax, p), b, p);

    if (y2 != right) {
        qDebug() << "ОШИБКА: Точка не лежит на кривой в scalarMul!";
        return {0, 0, true};
    }

    Point R = {0, 0, true};
    Point Q = P;
    cpp_int n = k;

    while (n > 0) {
        if (n & 1) {
            R = pointAdd(R, Q);
        }
        Q = pointDouble(Q);
        n >>= 1;
    }

    return R;
}

// ---------------- Утилиты ----------------
std::vector<uint8_t> MainWindow::randomBytes(size_t len) {
    std::vector<uint8_t> result(len);
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 255);

    for (size_t i = 0; i < len; i++) {
        result[i] = dis(gen);
    }
    return result;
}

cpp_int MainWindow::bytesToBigInt(const std::vector<uint8_t>& bytes) {
    cpp_int result = 0;
    for (uint8_t byte : bytes) {
        result = (result << 8) | byte;
    }
    return result;
}

std::vector<uint8_t> MainWindow::bigIntToBytes(const cpp_int& num, size_t len) {
    std::vector<uint8_t> result(len, 0);
    cpp_int temp = num;
    for (int i = len - 1; i >= 0 && temp > 0; --i) {
        result[i] = static_cast<uint8_t>(temp & 0xFF);
        temp >>= 8;
    }
    return result;
}

std::string MainWindow::bigIntToHex(const cpp_int& num) {
    std::stringstream ss;
    ss << std::hex << num;
    std::string result = ss.str();

    // Удаляем возможный префикс "0x"
    if (result.length() > 1 && result[0] == '0' && result[1] == 'x') {
        result = result.substr(2);
    }

    // Дополняем нулями слева до 64 символов
    while (result.length() < 64) {
        result = "0" + result;
    }

    return result;
}

cpp_int MainWindow::hexToBigInt(const std::string& hex) {
    return cpp_int("0x" + hex);
}

std::string MainWindow::bytesToHex(const std::vector<uint8_t>& bytes) {
    std::ostringstream ss;
    ss << std::hex << std::setfill('0');
    for (size_t i = 0; i < bytes.size(); ++i)
        ss << std::setw(2) << static_cast<unsigned>(bytes[i]);
    return ss.str();
}

std::vector<uint8_t> MainWindow::hexToBytes(const std::string& hex) {
    std::vector<uint8_t> bytes;
    std::string cleanedHex = hex;
    cleanedHex.erase(std::remove_if(cleanedHex.begin(), cleanedHex.end(),
                                    [](char c) { return !std::isxdigit(c); }), cleanedHex.end());
    for (size_t i = 0; i < cleanedHex.length(); i += 2) {
        std::string byteString = cleanedHex.substr(i, 2);
        uint8_t byte = static_cast<uint8_t>(std::stoul(byteString, nullptr, 16));
        bytes.push_back(byte);
    }
    return bytes;
}

bool MainWindow::writeHexToFile(const QString &path, const QByteArray &data) {
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(data);
    f.close();
    return true;
}

QByteArray MainWindow::readHexFromFile(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QByteArray();
    QByteArray d = f.readAll();
    f.close();
    return d;
}

// ---------------- Хеширование ----------------
void MainWindow::computeStreebog(const uint8_t* message, size_t len, uint8_t* hash, int bits)
{

    auto xor512 = [](const uint8_t* a, const uint8_t* b, uint8_t* r){
        for(int i=0;i<64;i++) r[i]=a[i]^b[i];
    };

    auto S=[&](uint8_t* s){for(int i=0;i<64;i++) s[i]=pi[s[i]];};
    auto P=[&](uint8_t* s){uint8_t t[64]; for(int i=0;i<64;i++) t[i]=s[tau[i]]; memcpy(s,t,64);};

    auto l64=[&](uint64_t in){uint64_t out=0; for(int i=0;i<64;i++) if(in&(1ULL<<i)) out^=A_rows[i]; return out;};
    auto L=[&](uint8_t* s){uint64_t w[8]; memcpy(w,s,64); for(int i=0;i<8;i++) w[i]=l64(w[i]); memcpy(s,w,64);};

    auto key_schedule=[&](uint8_t* K,int i){
        uint8_t t[64]; memcpy(t,C_const[i],64); xor512(K,t,K); S(K); P(K); L(K);
    };

    auto E=[&](const uint8_t* K,const uint8_t* m,uint8_t* res){
        uint8_t s[64]; xor512(K,m,s); uint8_t rk[64]; memcpy(rk,K,64);
        for(int i=0;i<12;i++){ S(s); P(s); L(s); key_schedule(rk,i); xor512(s,rk,s); }
        memcpy(res,s,64);
    };

    auto g=[&](const uint8_t* N,const uint8_t* m,const uint8_t* h,uint8_t* out){
        uint8_t K[64]; xor512(h,N,K); S(K); P(K); L(K);
        uint8_t t[64]; E(K,m,t); xor512(t,h,t); xor512(t,m,out);
    };

    auto add_mod512=[&](uint8_t* a,const uint8_t* b,uint8_t* r){
        uint64_t carry=0; for(int i=0;i<64;i++){uint64_t s=(uint64_t)a[i]+b[i]+carry; r[i]=s&0xFF; carry=s>>8;}
    };

    uint8_t h[64], N[64]={0}, Sigma[64]={0};
    memset(h,bits==512?0x00:0x01,64);

    size_t pos=0;
    while(len-pos>=64){
        uint8_t m[64]; memcpy(m,message+pos,64);
        g(N,m,h,h);

        uint8_t block_len[64]={0}; block_len[0]=0x00; block_len[1]=0x02; // 512 бит
        add_mod512(N,block_len,N);
        add_mod512(Sigma,m,Sigma);
        pos+=64;
    }

    uint8_t pad[64]={0}; size_t rem=len-pos;
    if(rem) memcpy(pad,message+pos,rem);
    pad[rem]=0x01;

    g(N,pad,h,h);

    uint8_t last_len[64]={0};
    last_len[0]=static_cast<uint8_t>(rem*8);
    add_mod512(N,last_len,N);
    add_mod512(Sigma,pad,Sigma);

    uint8_t ZERO64[64]={0};
    g(ZERO64,N,h,h);
    g(ZERO64,Sigma,h,h);

    memcpy(hash,h,bits/8);
}



std::vector<uint8_t> MainWindow::computeHash(const std::string& message, const std::string& algo) {
    std::vector<uint8_t> hash(  algo == "GOST 34.11-256" ? 32 : 64);


        int bits = (algo == "GOST 34.11-512") ? 512 : 256;
        computeStreebog(reinterpret_cast<const uint8_t*>(message.data()), message.size(), hash.data(), bits);

    return hash;
}


void MainWindow::showHash() {
    std::string msg = inputData.isEmpty() ? inputText->toPlainText().toStdString() :
                          std::string(inputData.constData(), inputData.size());

    std::string algo = hashAlgoCombo->currentText().toStdString();
    std::vector<uint8_t> digest = computeHash(msg, algo);


    QString hexHash = QString::fromStdString(bytesToHex(digest));


    QString formattedHash;
    for (int i = 0; i < hexHash.length(); i += 2) {
        if (i > 0) formattedHash += " ";
        formattedHash += hexHash.mid(i, 2);
    }

    QString hashInfo = QString("Алгоритм: %1\nРазмер: %2 бит\nХеш: %3")
                           .arg(algo.c_str())
                           .arg(digest.size() * 8)
                           .arg(formattedHash);

    hashText->setPlainText(hashInfo);
    statusLabel->setText("Хеш вычислен");

    QMessageBox hashDialog(this);
    hashDialog.setWindowTitle("Вычисленный хеш");
    hashDialog.setText(hashInfo);
    hashDialog.exec();
}

// ---------------- UI slots ----------------
void MainWindow::loadFile() {
    QString fn = QFileDialog::getOpenFileName(this, "Открыть файл");
    if (fn.isEmpty()) return;
    QFile f(fn);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл");
        return;
    }
    inputData = f.readAll();
    inputText->setPlainText("(файл загружен) " + fn);
    statusLabel->setText("Файл загружен");
}

void MainWindow::generateKeys() {
    do {
        auto rand_bytes = randomBytes(32);
        priv_d = bytesToBigInt(rand_bytes);
        priv_d &= cpp_int("0x7FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF"); // убедиться что число положительное
    } while (isZero(priv_d) || compare(priv_d, q) >= 0);

    pub_Q = scalarMul(priv_d, G);

    privKeyText->setPlainText("d = " + QString::fromStdString(bigIntToHex(priv_d)));
    pubKeyText->setPlainText("Q.x = " + QString::fromStdString(bigIntToHex(pub_Q.x)) +
                             "\nQ.y = " + QString::fromStdString(bigIntToHex(pub_Q.y)));
    statusLabel->setText("Ключи сгенерированы");
}

void MainWindow::signMessage() {
    std::string msg = inputData.isEmpty() ? inputText->toPlainText().toStdString() :
                          std::string(inputData.constData(), inputData.size());

    if (msg.empty() || isZero(priv_d)) {
        QMessageBox::warning(this, "Ошибка", "Нет сообщения или ключа для подписи");
        return;
    }

    std::string algo = hashAlgoCombo->currentText().toStdString();
    std::vector<uint8_t> digest = computeHash(msg, algo);

    cpp_int e = bytesToBigInt(digest);
    e = mod(e, q);
    if (isZero(e)) e = 1;

    cpp_int r = 0, s = 0;
    bool signature_created = false;

    for (int attempt = 0; attempt < 100 && !signature_created; attempt++) {
        cpp_int k;
        do {
            auto rand_bytes = randomBytes(32);
            k = bytesToBigInt(rand_bytes);
            k &= cpp_int("0x7FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
        } while (isZero(k) || compare(k, q) >= 0);

        Point R = scalarMul(k, G);
        if (R.inf) continue;

        r = mod(R.x, q);
        if (isZero(r)) continue;

        cpp_int rd = mulMod(r, priv_d, q);
        cpp_int ke = mulMod(k, e, q);
        s = addMod(rd, ke, q);

        if (!isZero(s)) {
            signature_created = true;
        }
    }

    if (!signature_created || isZero(r) || isZero(s)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось создать валидную подпись");
        return;
    }

    std::vector<uint8_t> r_bytes = bigIntToBytes(r, 32);
    std::vector<uint8_t> s_bytes = bigIntToBytes(s, 32);
    std::vector<uint8_t> signature(64);
    std::copy(r_bytes.begin(), r_bytes.end(), signature.begin());
    std::copy(s_bytes.begin(), s_bytes.end(), signature.begin() + 32);

    signatureText->setPlainText(QString::fromStdString(bytesToHex(signature)));
    statusLabel->setText("Подпись создана");
}

void MainWindow::verifySignature() {
    std::string msg = inputData.isEmpty() ? inputText->toPlainText().toStdString() :
                          std::string(inputData.constData(), inputData.size());

    if (msg.empty() || pub_Q.inf) {
        QMessageBox::warning(this, "Ошибка", "Нет сообщения или публичного ключа");
        return;
    }

    QString sigHex = signatureText->toPlainText().trimmed();
    if (sigHex.length() != 128) {
        QMessageBox::warning(this, "Ошибка", "Неверный формат подписи (ожидается 128 hex-символов)");
        return;
    }

    std::vector<uint8_t> signature = hexToBytes(sigHex.toStdString());
    if (signature.size() != 64) {
        QMessageBox::warning(this, "Ошибка", "Неверная длина подписи");
        return;
    }

    std::vector<uint8_t> r_bytes(signature.begin(), signature.begin() + 32);
    std::vector<uint8_t> s_bytes(signature.begin() + 32, signature.end());
    cpp_int r = bytesToBigInt(r_bytes);
    cpp_int s = bytesToBigInt(s_bytes);

    if (isZero(r) || isZero(s) || compare(r, q) >= 0 || compare(s, q) >= 0) {
        statusLabel->setText("Подпись неверна - недопустимые значения r или s");
        QMessageBox::information(this, "Результат", "Подпись неверна - недопустимые значения r или s");
        return;
    }

    std::string algo = hashAlgoCombo->currentText().toStdString();
    std::vector<uint8_t> digest = computeHash(msg, algo);

    cpp_int e = bytesToBigInt(digest);
    e = mod(e, q);
    if (isZero(e)) e = 1;

    cpp_int v = modInv(e, q);
    cpp_int z1 = mulMod(s, v, q);
    cpp_int z2 = mulMod(mod(q - r, q), v, q);

    Point z1P = scalarMul(z1, G);
    Point z2Q = scalarMul(z2, pub_Q);

    if (z1P.inf || z2Q.inf) {
        statusLabel->setText("Подпись неверна - ошибка вычисления точек");
        QMessageBox::information(this, "Результат", "Подпись неверна - ошибка вычисления точек");
        return;
    }

    Point C = pointAdd(z1P, z2Q);

    if (C.inf) {
        statusLabel->setText("Подпись неверна - результирующая точка в бесконечности");
        QMessageBox::information(this, "Результат", "Подпись неверна - результирующая точка в бесконечности");
        return;
    }

    cpp_int R = mod(C.x, q);
    bool valid = (compare(R, r) == 0);

    if (valid) {
        statusLabel->setText("Подпись верна");
        QMessageBox::information(this, "Результат", "Подпись верна");
    } else {
        statusLabel->setText("Подпись неверна");
        QMessageBox::information(this, "Результат", " Подпись неверна");
        qDebug() << "R:" << QString::fromStdString(bigIntToHex(R));
        qDebug() << "r:" << QString::fromStdString(bigIntToHex(r));
        qDebug() << "e:" << QString::fromStdString(bigIntToHex(e));
    }
}

void MainWindow::saveKeysToFiles() {
    if (isZero(priv_d) || pub_Q.inf) {
        QMessageBox::warning(this, "Ошибка", "Нет ключей для сохранения");
        return;
    }

    QString privPath = QFileDialog::getSaveFileName(this, "Сохранить приватный ключ");
    if (!privPath.isEmpty()) {
        writeHexToFile(privPath, QByteArray::fromStdString(bigIntToHex(priv_d)));
    }

    QString pubPath = QFileDialog::getSaveFileName(this, "Сохранить публичный ключ");
    if (!pubPath.isEmpty()) {
        QString data = QString::fromStdString(bigIntToHex(pub_Q.x)) + "\n" +
                       QString::fromStdString(bigIntToHex(pub_Q.y));
        writeHexToFile(pubPath, data.toUtf8());
    }
    statusLabel->setText("Ключи сохранены");
}

void MainWindow::loadKeysFromFiles() {
    QString privPath = QFileDialog::getOpenFileName(this, "Загрузить приватный ключ");
    if (!privPath.isEmpty()) {
        QByteArray data = readHexFromFile(privPath);
        priv_d = hexToBigInt(data.toStdString());
    }

    QString pubPath = QFileDialog::getOpenFileName(this, "Загрузить публичный ключ");
    if (!pubPath.isEmpty()) {
        QByteArray data = readHexFromFile(pubPath);
        QStringList coords = QString(data).split('\n');
        if (coords.size() >= 2) {
            pub_Q.x = hexToBigInt(coords[0].toStdString());
            pub_Q.y = hexToBigInt(coords[1].toStdString());
            pub_Q.inf = false;
        }
    }

    privKeyText->setPlainText(isZero(priv_d) ? "" : "d = " + QString::fromStdString(bigIntToHex(priv_d)));
    pubKeyText->setPlainText(pub_Q.inf ? "" :
                                 "Q.x = " + QString::fromStdString(bigIntToHex(pub_Q.x)) +
                                     "\nQ.y = " + QString::fromStdString(bigIntToHex(pub_Q.y)));
    statusLabel->setText("Ключи загружены");
}

void MainWindow::saveSignatureToFile() {
    QString path = QFileDialog::getSaveFileName(this, "Сохранить подпись");
    if (!path.isEmpty()) {
        writeHexToFile(path, signatureText->toPlainText().toUtf8());
    }
    statusLabel->setText("Подпись сохранена");
}

void MainWindow::loadSignatureFromFile() {
    QString path = QFileDialog::getOpenFileName(this, "Загрузить подпись");
    if (!path.isEmpty()) {
        QByteArray data = readHexFromFile(path);
        signatureText->setPlainText(data);
    }
    statusLabel->setText("Подпись загружена");
}

void MainWindow::debugPointCheck() {
    qDebug() << "=== Детальная проверка точки G ===";

    cpp_int y2 = mulMod(G.y, G.y, p);
    cpp_int x2 = mulMod(G.x, G.x, p);
    cpp_int x3 = mulMod(x2, G.x, p);
    cpp_int ax = mulMod(a, G.x, p);
    cpp_int x3_plus_ax = addMod(x3, ax, p);
    cpp_int right = addMod(x3_plus_ax, b, p);

    qDebug() << "y²:" << QString::fromStdString(y2.str(0, std::ios::hex));
    qDebug() << "x²:" << QString::fromStdString(x2.str(0, std::ios::hex));
    qDebug() << "x³:" << QString::fromStdString(x3.str(0, std::ios::hex));
    qDebug() << "a*x:" << QString::fromStdString(ax.str(0, std::ios::hex));
    qDebug() << "x³ + a*x:" << QString::fromStdString(x3_plus_ax.str(0, std::ios::hex));
    qDebug() << "x³ + a*x + b:" << QString::fromStdString(right.str(0, std::ios::hex));
    qDebug() << "G.x:" << QString::fromStdString(bigIntToHex(G.x));
    qDebug() << "G.y:" << QString::fromStdString(bigIntToHex(G.y));

    if (y2 == right) {
        qDebug() << " Точка G лежит на кривой";
    } else {
        qDebug() << " Точка G НЕ лежит на кривой";
        cpp_int diff = subMod(y2, right, p);
        qDebug() << "Разница:" << QString::fromStdString(diff.str(0, std::ios::hex));
    }
    qDebug() << "=================================";
}




