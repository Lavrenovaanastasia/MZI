#include "mainwindow.h"
#include <QGroupBox>
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QMessageBox>
#include <cmath>
#include <random>
#include <vector>


// ---------------- UI  ----------------
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), priv_kb(0), pub_Pb{0, 0, true}
{
    QWidget *central = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(central);
    QGroupBox *curveGroup = new QGroupBox("Эллиптическая Кривая");
    QVBoxLayout *curveLayout = new QVBoxLayout(curveGroup);
    mainLayout->addWidget(curveGroup, 1);
    curveFormulaLabel = new QLabel();
    curveLayout->addWidget(curveFormulaLabel);

    curveWidget = new ECCurveWidget();
    curveWidget->setMinimumSize(400, 400);
    curveLayout->addWidget(curveWidget);

    QWidget *rightInterfaceWidget = new QWidget();
    QVBoxLayout *rightInterfaceLayout = new QVBoxLayout(rightInterfaceWidget);
    rightInterfaceLayout->setSpacing(10);
    mainLayout->addWidget(rightInterfaceWidget, 0);


    QGroupBox *keyGroup = new QGroupBox("Ключи пользователя1 ");
    QVBoxLayout *keyLayout = new QVBoxLayout(keyGroup);
    pubKeyText = new QTextEdit();
    pubKeyText->setReadOnly(true);
    pubKeyText->setFixedHeight(100);
    keyLayout->addWidget(new QLabel("Открытый ключ Pb (x, y):"));
    keyLayout->addWidget(pubKeyText);
    QPushButton *genKeysBtn = new QPushButton("1. Сгенерировать ключи (Pb = kb*G)");
    keyLayout->addWidget(genKeysBtn);
    rightInterfaceLayout->addWidget(keyGroup);

    QGroupBox *encGroup = new QGroupBox("Шифрование (пользователь 2)");
    QVBoxLayout *encLayout = new QVBoxLayout(encGroup);
    messageEdit = new QLineEdit();
    messageEdit->setPlaceholderText("Введите текстовое сообщение (буквы или цифры)");
    messageEdit->setText("Hello!");
    QPushButton *encryptBtn = new QPushButton("2. Зашифровать (C1 = r*G, C2 = Pm + r*Pb)");
    encLayout->addWidget(new QLabel("Сообщение m:"));
    encLayout->addWidget(messageEdit);
    encLayout->addWidget(encryptBtn);
    encryptedText = new QTextEdit();
    encryptedText->setReadOnly(true);
    encryptedText->setFixedHeight(100);
    encLayout->addWidget(new QLabel("Шифротекст (C1, C2):"));
    encLayout->addWidget(encryptedText);
    rightInterfaceLayout->addWidget(encGroup);

    QGroupBox *decGroup = new QGroupBox("Дешифрование (пользователя1)");
    QVBoxLayout *decLayout = new QVBoxLayout(decGroup);
    QPushButton *decryptBtn = new QPushButton("3. Расшифровать (Pm = C2 - kb*C1)");
    decLayout->addWidget(decryptBtn);
    decryptedText = new QTextEdit();
    decryptedText->setReadOnly(true);
    decryptedText->setFixedHeight(100);
    decLayout->addWidget(new QLabel("Расшифрованное сообщение:"));
    decLayout->addWidget(decryptedText);
    rightInterfaceLayout->addWidget(decGroup);

    rightInterfaceLayout->addStretch(1);

    setCentralWidget(central);
    resize(1000, 700);
    setMinimumSize(850, 650);
    setWindowTitle("Криптосистема Эль-Гамаля на ЭК");

    connect(genKeysBtn, &QPushButton::clicked, this, &MainWindow::generateKeys);
    connect(encryptBtn, &QPushButton::clicked, this, &MainWindow::encryptMessage);
    connect(decryptBtn, &QPushButton::clicked, this, &MainWindow::decryptMessage);

    initCurveParams();
    displayCurveFormula();
}

void MainWindow::initCurveParams() {
    //P_k= k*G
    //точка = точка'- d*P_k= (точка + k*d*G)-d*k*G
    // p = 2^256 - 2^32 - 977
    p = cpp_int("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F");
    a = cpp_int("-3");
    b = cpp_int("3");
    q = cpp_int("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEB26C451733C");

    G.x = cpp_int("0x0000000000000000000000000000000000000000000000000000000000000001");
    G.y = cpp_int("0x058564032C59A7E46714E5D4B2D8525F39626507A2338A9C1046A0B5994F8A39");
    G.inf = false;

    QMap<QString, CartesianPoint> vizPoints;
    vizPoints["G"] = pointToCartesian(G);
    curveWidget->setCryptoPoints(vizPoints);
}

// ---------------- Арифметические функции ----------------
cpp_int MainWindow::addMod(const cpp_int& x, const cpp_int& y, const cpp_int& m) {
    return (x + y) % m;
}

cpp_int MainWindow::subMod(const cpp_int& x, const cpp_int& y, const cpp_int& m) {
    cpp_int res = x - y;
    if (res < 0) res += m;
    return res % m;
}

cpp_int MainWindow::mulMod(const cpp_int& x, const cpp_int& y, const cpp_int& m) {
    return (x * y) % m;
}

cpp_int MainWindow::mod(const cpp_int& x, const cpp_int& m) {
    cpp_int res = x % m;
    if (res < 0) res += m;
    return res;
}

cpp_int MainWindow::modInv(const cpp_int& a, const cpp_int& m) {
    cpp_int mm = m;
    cpp_int aa = a;
    cpp_int x = 1, y = 0;

    if (mm == 1) return 0;

    while (aa > 1) {
        cpp_int q_val = aa / mm;
        cpp_int t = mm;
        mm = cpp_int(aa % mm);
        aa = t;
        t = y;
        y = x - q_val * y;
        x = t;
    }

    if (x < 0) x += m;
    return x;
}

cpp_int MainWindow::powerMod(cpp_int base, cpp_int exp, const cpp_int& mod) {
    cpp_int res = 1;
    base = base % mod;
    while (exp > 0) {
        if (exp & 1) res = mulMod(res, base, mod);
        base = mulMod(base, base, mod);
        exp >>= 1;
    }
    return res;
}


// ---------------- Операции с точками ЭК ----------------
MainWindow::Point MainWindow::pointAdd(const Point &P, const Point &Q) {
    if (P.inf) return Q;
    if (Q.inf) return P;

    cpp_int x1 = P.x, y1 = P.y;
    cpp_int x2 = Q.x, y2 = Q.y;

    if (x1 == x2) {
        // P == Q
        if (y1 == y2) {
            return pointDouble(P);
        }
        if (y1 == subMod(0, y2, p)) {
            return {0, 0, true}; // Точка в бесконечности
        }
        return {0, 0, true};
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
    if (P.inf || P.y == 0) {
        return {0, 0, true};
    }

    cpp_int x1 = P.x, y1 = P.y;
    cpp_int numerator = addMod(mulMod(3, mulMod(x1, x1, p), p), a, p);
    cpp_int denominator = mulMod(2, y1, p);
    cpp_int denominator_inv = modInv(denominator, p);
    cpp_int lambda = mulMod(numerator, denominator_inv, p);
    cpp_int x3 = subMod(mulMod(lambda, lambda, p), mulMod(2, x1, p), p);
    cpp_int y3 = subMod(mulMod(lambda, subMod(x1, x3, p), p), y1, p);

    return {x3, y3, false};
}

MainWindow::Point MainWindow::scalarMul(const cpp_int& k, const Point &P) {
    if (k == 0 || P.inf) {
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

// ---------------- Тексто ----------------
cpp_int MainWindow::stringToCppInt(const QString& s) {
    QByteArray ba = s.toUtf8();
    cpp_int result = 0;
    for (int i = 0; i < ba.size(); ++i) {
        result = (result << 8) | (unsigned char)ba.at(i);
    }
    return result;
}

//
QString MainWindow::cppIntToString(const cpp_int& m) {
    if (m == 0) return QString();
    cpp_int temp = m;
    QByteArray ba;
    int bit_length = (int)boost::multiprecision::msb(m) + 1;
    int byte_length = (bit_length + 7) / 8;
    for (int i = 0; i < byte_length; ++i) {
        unsigned char byte = (unsigned char)mod(temp, cpp_int(256)).convert_to<unsigned char>();
        ba.prepend(byte);
        temp >>= 8;
    }

    return QString::fromUtf8(ba);
}

// ---------------- Утилиты ----------------
cpp_int MainWindow::generateRandomScalar(const cpp_int& limit) {
    cpp_int result;
    std::random_device rd;
    std::mt19937 gen(rd());

    // > 0 и < q.
    do {
        // Генерируем случайное число
        std::vector<uint8_t> bytes(32);
        std::uniform_int_distribution<> dis(0, 255);
        for (size_t i = 0; i < 32; i++) {
            bytes[i] = dis(gen);
        }

        result = 0;
        for (uint8_t byte : bytes) {
            result = (result << 8) | byte;
        }

        result = mod(result, limit);

    } while (result == 0);

    return result;
}

MainWindow::Point MainWindow::findPointByMessage(const cpp_int& m) {
    if (m >= p / MESSAGE_MULTIPLIER) {
        return {0, 0, true};
    }

    // Поиск точки P_m: x = m * c + i, где i - небольшой счетчик
    cpp_int base_x = mulMod(m, MESSAGE_MULTIPLIER, p);

    for (int i = 0; i < MAX_TRIES; ++i) {
        cpp_int x = addMod(base_x, cpp_int(i), p);
        cpp_int x2 = mulMod(x, x, p);
        cpp_int x3 = mulMod(x2, x, p);
        cpp_int ax = mulMod(a, x, p);
        cpp_int y2 = addMod(addMod(x3, ax, p), b, p);
        cpp_int y = sqrtMod(y2, p);
        if (y != 0) {
            return {x, y, false};
        }
    }
    return {0, 0, true};
}


cpp_int MainWindow::findMessageByPoint(const Point& P) {
    if (P.inf) {
        return 0;
    }
    cpp_int x = P.x;
    cpp_int decrypted_m = x / MESSAGE_MULTIPLIER;
    return decrypted_m;
}

cpp_int MainWindow::sqrtMod(const cpp_int& a, const cpp_int& p) {
    if (a == 0) return 0;
    cpp_int exponent = (p - 1) / 2;
    cpp_int res = boost::multiprecision::powm(a, exponent, p);
    if (res != 1) {
        return 0;
    }

    exponent = (p + 1) / 4;
    return boost::multiprecision::powm(a, exponent, p);
}

// ---------------- Утилиты для визуализации ----------------
CartesianPoint MainWindow::pointToCartesian(const Point& P) {
    if (P.inf) return {0, 0};

    // Нормализация P.x
    uint16_t x_hash = P.x.convert_to<uint16_t>();
    double normalized_x = (double)x_hash / 65536.0;

    double min_x_curve = 1.3;
    double max_x_curve = 3.5;
    double x_demo = min_x_curve + normalized_x * (max_x_curve - min_x_curve);

    // y^2 = x^3 - 3x + 3
    double y_squared = x_demo * x_demo * x_demo - 3.0 * x_demo + 3.0;

    double y_demo = 0.0;
    if (y_squared >= 0.0) {
        double sqrt_y = std::sqrt(y_squared);
        cpp_int p_half = p / 2;

        // Выбираем знак
        if (P.y < p_half) {
            y_demo = sqrt_y; //  верхняяветви
        } else {
            y_demo = -sqrt_y;
        }
    } else {
         //  если  выпал из диапазона  точек
        if (P.y < p/2) {
             y_demo = 0.5;
        } else {
             y_demo = -0.5;
        }
    }

    return {x_demo, y_demo};
}


// ---------------- Основная логика Эль-Гамаля  ----------------
void MainWindow::generateKeys() {
    priv_kb = generateRandomScalar(q);
    pub_Pb = scalarMul(priv_kb, G);

    pubKeyText->setPlainText(
        QString("Секретный kb (d): %1\n").arg(QString::fromStdString(priv_kb.str())) +
        QString("Открытый Pb.x: %1\n").arg(QString::fromStdString(pub_Pb.x.str())) +
        QString("Открытый Pb.y: %1").arg(QString::fromStdString(pub_Pb.y.str()))
        );

    QMessageBox::information(this, "Готово", "Ключи пользователя1 сгенерированы.");

    QMap<QString, CartesianPoint> vizPoints;
    vizPoints["G"] = pointToCartesian(G);
    vizPoints["Pb"] = pointToCartesian(pub_Pb);
    curveWidget->setCryptoPoints(vizPoints);
}

void MainWindow::encryptMessage() {
    if (pub_Pb.inf) {
        QMessageBox::warning(this, "Ошибка", "Сначала сгенерируйте ключи пользователя1.");
        return;
    }

    QString message_qstr = messageEdit->text();
    if (message_qstr.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Сообщение не должно быть пустым.");
        return;
    }
    cpp_int m = stringToCppInt(message_qstr);

    if (m == 0) {
          QMessageBox::warning(this, "Ошибка", "Сообщение не может быть преобразовано в 0.");
          return;
    }

    if (m >= p / MESSAGE_MULTIPLIER) {
          QMessageBox::warning(this, "Ошибка", QString("Слишком длинное сообщение для кодирования в точку на этой кривой. Максимальная длина (UTF-8): %1 байт.").arg( (int)(boost::multiprecision::msb(p/MESSAGE_MULTIPLIER) + 1) / 8 ) );
          return;
    }


    Point Pm = findPointByMessage(m);
    if (Pm.inf) {
        QMessageBox::warning(this, "Ошибка", "Не удалось найти точку Pm для сообщения. Попробуйте другое сообщение (вероятность очень мала).");
        return;
    }

    cpp_int ka = generateRandomScalar(q);
    Point C1 = scalarMul(ka, G);
    Point Ke = scalarMul(ka, pub_Pb);
    Point C2 = pointAdd(Pm, Ke);

    encryptedText->setPlainText(
        "C1.x: " + QString::fromStdString(C1.x.str()) + "\n" +
        "C1.y: " + QString::fromStdString(C1.y.str()) + "\n" +
        "C2.x: " + QString::fromStdString(C2.x.str()) + "\n" +
        "C2.y: " + QString::fromStdString(C2.y.str())
        );

    QMessageBox::information(this, "Готово", "Сообщение зашифровано.");

    QMap<QString, CartesianPoint> vizPoints;
    vizPoints["G"] = pointToCartesian(G);
    vizPoints["Pb"] = pointToCartesian(pub_Pb);
    vizPoints["Pm"] = pointToCartesian(Pm);
    vizPoints["C1"] = pointToCartesian(C1);
    vizPoints["C2"] = pointToCartesian(C2);
    curveWidget->setCryptoPoints(vizPoints);
}

void MainWindow::decryptMessage() {
    if (priv_kb == 0) {
        QMessageBox::warning(this, "Ошибка", "Секретный ключ пользователя1 не установлен.");
        return;
    }

    QString enc_data = encryptedText->toPlainText();
    QStringList lines = enc_data.split('\n');
    if (lines.size() < 4) {
        QMessageBox::warning(this, "Ошибка", "Некорректный формат шифротекста.");
        return;
    }

    Point C1;
    C1.x = cpp_int(lines[0].section(":", 1).trimmed().toStdString());
    C1.y = cpp_int(lines[1].section(":", 1).trimmed().toStdString());
    C1.inf = false;

    Point C2;
    C2.x = cpp_int(lines[2].section(":", 1).trimmed().toStdString());
    C2.y = cpp_int(lines[3].section(":", 1).trimmed().toStdString());
    C2.inf = false;

    if (C1.inf || C2.inf) {
        QMessageBox::warning(this, "Ошибка", "Точки C1/C2 в бесконечности.");
        return;
    }

    Point Kd = scalarMul(priv_kb, C1);
    Point minusKd = Kd;
    minusKd.y = subMod(cpp_int(0), minusKd.y, p);
    Point Pm = pointAdd(C2, minusKd);
    cpp_int decrypted_m = findMessageByPoint(Pm);

    QString decrypted_str = cppIntToString(decrypted_m);

    decryptedText->setPlainText(
        "Расшифрованная точка Pm: " + Pm.toString() + "\n" +
        "Исходное сообщение (число): " + QString::fromStdString(decrypted_m.str()) + "\n" +
        "Исходное сообщение (текст): " + decrypted_str
        );

    QMessageBox::information(this, "Готово", "Сообщение расшифровано.");

    QMap<QString, CartesianPoint> vizPoints;
    vizPoints["G"] = pointToCartesian(G);
    vizPoints["Pb"] = pointToCartesian(pub_Pb);
    vizPoints["Pm"] = pointToCartesian(Pm);
    curveWidget->setCryptoPoints(vizPoints);
}

// --- График ---
void ECCurveWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    int w = width();
    int h = height();
    int centerX = w / 2;
    int centerY = h / 2;
    int scale = 80;
    painter.setPen(QPen(Qt::gray, 1, Qt::SolidLine));
    painter.drawLine(0, centerY, w, centerY);
    painter.drawLine(centerX, 0, centerX, h);
    painter.drawText(centerX + 5, centerY - 5, "0");
    painter.drawText(w - 15, centerY - 5, "X");
    painter.drawText(centerX + 5, 15, "Y");
    painter.setPen(QPen(Qt::red, 2, Qt::SolidLine));

    QPointF prevPointPlus(0, 0);
    QPointF prevPointMinus(0, 0);
    bool firstPlus = true;
    bool firstMinus = true;

    // Отрисовка  y^2 = x^3 - 3x + 3
    for (int i = 0; i < w; ++i) {
        double x_real = (double)(i - centerX) / scale;
        double y_squared = x_real * x_real * x_real - 3.0 * x_real + 3.0;

        if (y_squared >= 0) {
            double y_plus = std::sqrt(y_squared);
            double y_minus = -y_plus;

            // Верхняя ветвь
            QPointF currentPointPlus(i, centerY - (int)(y_plus * scale));
            if (!firstPlus) {
                painter.drawLine(prevPointPlus, currentPointPlus);
            }
            prevPointPlus = currentPointPlus;
            firstPlus = false;

            // Нижняя ветвь
            QPointF currentPointMinus(i, centerY - (int)(y_minus * scale));
            if (!firstMinus) {
                painter.drawLine(prevPointMinus, currentPointMinus);
            }
            prevPointMinus = currentPointMinus;
            firstMinus = false;
        } else {
            firstPlus = true;
            firstMinus = true;
        }
    }

    // Отрисовка точек
    for (auto it = cryptoPoints.constBegin(); it != cryptoPoints.constEnd(); ++it) {
        QPointF pt(centerX + it.value().x * scale, centerY - it.value().y * scale);
        QColor color;
        QString label = it.key();

        if (label == "G") {
            color = Qt::blue;
        } else if (label == "Pb") {
            color = Qt::green;
        } else if (label == "Pm") {
            color = Qt::magenta;
        } else if (label == "C1") {
            color = Qt::cyan;
        } else if (label == "C2") {
            color = Qt::yellow;
        } else {
            color = Qt::darkRed;
        }

        painter.setBrush(QBrush(color));
        painter.setPen(QPen(Qt::black, 1));
        painter.drawEllipse(pt, 5, 5);
        painter.drawText(pt.x() + 8, pt.y() - 5, label);
    }
}

void MainWindow::displayCurveFormula() {
    QString formula = QString("Кривая:  y^2 = x^3 - 3x + 3  (mod p)");

    QString params = QString( "Параметры: \np: %1 \na: %2 \nb: %3 \nБазовая точка G: (%4, %5)").arg(
        QString::fromStdString(p.str()),
        QString::fromStdString(a.str()),
        QString::fromStdString(b.str()),
        QString::fromStdString(G.x.str()),
        QString::fromStdString(G.y.str())
    );


    curveFormulaLabel->setText(formula + "\n\n" + params);
}
