#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QMessageBox>
#include <QGroupBox>
#include <QMap>
#include <random>
#include <boost/multiprecision/cpp_int.hpp>
#include <sstream>
#include <QPainter>
#include <cmath>
#include <QGroupBox>

using boost::multiprecision::cpp_int;

struct CartesianPoint {
    double x;
    double y;
};

class ECCurveWidget : public QWidget
{
    Q_OBJECT
public:
    ECCurveWidget(QWidget *parent = nullptr) : QWidget(parent) {}

    void setCryptoPoints(const QMap<QString, CartesianPoint>& points) {
        cryptoPoints = points;
        update();
    }

    void clearCryptoPoints() {
        cryptoPoints.clear();
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QMap<QString, CartesianPoint> cryptoPoints;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow() = default;

    void decryptMessage();

private slots:
    void generateKeys();
    void encryptMessage();

private:
    struct Point {
        cpp_int x;
        cpp_int y;
        bool inf;

        bool operator==(const Point& other) const {
            if (inf && other.inf) return true;
            if (inf || other.inf) return false;
            return x == other.x && y == other.y;
        }

        QString toString() const {
            if (inf) return "O (Точка в бесконечности)";
            return QString("(%1, %2)").arg(QString::fromStdString(x.str(0, std::ios::hex)), QString::fromStdString(y.str(0, std::ios::hex)));
        }
    };

    cpp_int p;
    cpp_int a;
    cpp_int b;
    cpp_int q;
    Point G;

    const cpp_int MESSAGE_MULTIPLIER = 1000;
    const int MAX_TRIES = 100;

    cpp_int priv_kb;
    Point pub_Pb;

    // UI элементы
    QLineEdit *messageEdit;
    QTextEdit *pubKeyText;
    QTextEdit *encryptedText;
    QTextEdit *decryptedText;
    QLabel *curveFormulaLabel;
    ECCurveWidget *curveWidget;
    cpp_int stringToCppInt(const QString& s);
    QString cppIntToString(const cpp_int& m);
    cpp_int addMod(const cpp_int& x, const cpp_int& y, const cpp_int& m);
    cpp_int subMod(const cpp_int& x, const cpp_int& y, const cpp_int& m);
    cpp_int mulMod(const cpp_int& x, const cpp_int& y, const cpp_int& m);
    cpp_int modInv(const cpp_int& a, const cpp_int& m);
    cpp_int mod(const cpp_int& x, const cpp_int& m);
    cpp_int sqrtMod(const cpp_int& a, const cpp_int& p);
    Point pointAdd(const Point &P, const Point &Q);
    Point pointDouble(const Point &P);
    Point scalarMul(const cpp_int& k, const Point &P);
    void initCurveParams();
    void displayCurveFormula();
    cpp_int generateRandomScalar(const cpp_int& limit);
    Point findPointByMessage(const cpp_int& m);
    cpp_int findMessageByPoint(const Point& P);
    cpp_int powerMod(cpp_int base, cpp_int exp, const cpp_int& mod);
    CartesianPoint pointToCartesian(const Point& P);
};

#endif // MAINWINDOW_H
