#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <boost/multiprecision/cpp_int.hpp>


using namespace boost::multiprecision;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);

    struct Point {
        cpp_int x, y;
        bool inf;
    };

private slots:
    void loadFile();
    void generateKeys();
    void signMessage();
    void verifySignature();
    void saveKeysToFiles();
    void loadKeysFromFiles();
    void saveSignatureToFile();
    void loadSignatureFromFile();

private:
    void initCurveParams();
    void debugPointCheck();

    // Арифметические функции
    cpp_int addMod(const cpp_int& x, const cpp_int& y, const cpp_int& m);
    cpp_int subMod(const cpp_int& x, const cpp_int& y, const cpp_int& m);
    cpp_int mulMod(const cpp_int& x, const cpp_int& y, const cpp_int& m);
    cpp_int mod(const cpp_int& x, const cpp_int& m);
    cpp_int modInv(const cpp_int& a, const cpp_int& m);
    int compare(const cpp_int& a, const cpp_int& b);
    bool isZero(const cpp_int& a);

    // Операции с точками эллиптической кривой
    Point pointAdd(const Point &P, const Point &Q);
    Point pointDouble(const Point &P);
    Point scalarMul(const cpp_int& k, const Point &P);

    // Утилиты
    std::vector<uint8_t> randomBytes(size_t len);
    cpp_int bytesToBigInt(const std::vector<uint8_t>& bytes);
    std::vector<uint8_t> bigIntToBytes(const cpp_int& num, size_t len);
    std::string bigIntToHex(const cpp_int& num);
    cpp_int hexToBigInt(const std::string& hex);
    std::string bytesToHex(const std::vector<uint8_t>& bytes);
    std::vector<uint8_t> hexToBytes(const std::string& hex);
    bool writeHexToFile(const QString &path, const QByteArray &data);
    QByteArray readHexFromFile(const QString &path);

    // Хеширование
    void computeStreebog(const uint8_t* msg, size_t len, uint8_t* hash, int bits);
    void computeSHA1(const uint8_t* message, size_t len, uint8_t* hash);
    std::vector<uint8_t> computeHash(const std::string& message, const std::string& algo);

    // Параметры UI
    QTextEdit *inputText;
    QPushButton *loadFileBtn, *genKeysBtn, *signBtn, *verifyBtn;
    QPushButton *saveKeysBtn, *loadKeysBtn, *saveSigBtn, *loadSigBtn;
    QComboBox *hashAlgoCombo;
    QTextEdit *privKeyText, *pubKeyText, *signatureText;
    QLabel *statusLabel;
    QByteArray inputData;




    QComboBox *keyGenMethodCombo;


    void showHash();

    QTextEdit *hashText;  // Новое поле для отображения хеша
    QPushButton *showHashBtn;  // Кнопка для показа хеша

    // Параметры кривой
    cpp_int p, a, b, q;
    cpp_int priv_d;
    Point G, pub_Q;
};

#endif // MAINWINDOW_H
