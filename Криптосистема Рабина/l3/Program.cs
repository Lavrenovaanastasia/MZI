using System;
using System.IO;
using System.Numerics;
using System.Text;
using System.Windows.Forms;
using System.Linq;
using System.Threading;

namespace RabinCrypto
{
   
    public static class PrimeExtensions
    {
       
        private static readonly ThreadLocal<Random> s_Gen = new ThreadLocal<Random>(() => new Random());

        public static Random Gen => s_Gen.Value;

        public static bool IsProbablyPrime(this BigInteger value, int witnesses = 10)
        {
            if (value <= 1) return false;
            if (witnesses <= 0) witnesses = 10;

            BigInteger d = value - 1;
            int s = 0;

            while (d % 2 == 0)
            {
                d /= 2;
                s += 1;
            }

            byte[] bytes = new byte[value.ToByteArray().LongLength];
            BigInteger a;

            for (int i = 0; i < witnesses; i++)
            {
                do
                {
                    Gen.NextBytes(bytes);
                    a = new BigInteger(bytes.Concat(new byte[] { 0 }).ToArray());
                }
                while (a < 2 || a >= value - 2);

                BigInteger x = BigInteger.ModPow(a, d, value);
                if (x == 1 || x == value - 1) continue;

                for (int r = 1; r < s; r++)
                {
                    x = BigInteger.ModPow(x, 2, value);
                    if (x == 1) return false;
                    if (x == value - 1) break;
                }

                if (x != value - 1) return false;
            }

            return true;
        }
    }

    public class Program : Form
    {
        private TextBox tbMessage, tbEncrypted, tbDecrypted;
        private Button btnGenKeys, btnEncryptText, btnDecryptText, btnEncryptFile, btnDecryptFile;

        private BigInteger p, q, n;

        [STAThread]
        public static void Main()
        {
            Application.EnableVisualStyles();
            Application.Run(new Program());
        }

        public Program()
        {
            Text = "Шифр Рабина";
            Width = 600;
            Height = 250;

            Label lblMessage = new Label { Text = "Сообщение:", Left = 10, Top = 20, Width = 100 };
            tbMessage = new TextBox { Left = 120, Top = 20, Width = 400 };

            Label lblEncrypted = new Label { Text = "Зашифр.:", Left = 10, Top = 60, Width = 100 };
            tbEncrypted = new TextBox { Left = 120, Top = 60, Width = 400 };

            Label lblDecrypted = new Label { Text = "Расшифр.:", Left = 10, Top = 100, Width = 100 };
            tbDecrypted = new TextBox { Left = 120, Top = 100, Width = 400 };

            btnGenKeys = new Button { Text = "Сгенерировать ключи", Left = 10, Top = 140, Width = 150 };
            btnEncryptText = new Button { Text = "Зашифровать текст", Left = 170, Top = 140, Width = 150 };
            btnDecryptText = new Button { Text = "Расшифровать текст", Left = 330, Top = 140, Width = 150 };

            btnEncryptFile = new Button { Text = "Зашифровать файл", Left = 10, Top = 180, Width = 150 };
            btnDecryptFile = new Button { Text = "Расшифровать файл", Left = 170, Top = 180, Width = 150 };

            Controls.AddRange(new Control[] {
                lblMessage, tbMessage,
                lblEncrypted, tbEncrypted,
                lblDecrypted, tbDecrypted,
                btnGenKeys, btnEncryptText, btnDecryptText, btnEncryptFile, btnDecryptFile
            });

            btnGenKeys.Click += BtnGenKeys_Click;
            btnEncryptText.Click += BtnEncryptText_Click;
            btnDecryptText.Click += BtnDecryptText_Click;
            btnEncryptFile.Click += BtnEncryptFile_Click;
            btnDecryptFile.Click += BtnDecryptFile_Click;
        }

        private void BtnGenKeys_Click(object sender, EventArgs e)
        {
            p = GeneratePrime(256); 
            q = GeneratePrime(256);
            while (p == q)
                q = GeneratePrime(256);
            n = p * q;
            MessageBox.Show($"Ключи сгенерированы!\np={p}, q={q}, n={n}");
        }

        private void BtnEncryptText_Click(object sender, EventArgs e)
        {
            if (n == 0)
            {
                MessageBox.Show("Сначала сгенерируйте ключи!");
                return;
            }

            string text = tbMessage.Text;
            byte[] bytes = Encoding.UTF8.GetBytes(text);
            byte[] padded = AddPadding(bytes);
            BigInteger m = ToPositiveBigInteger(padded);
            if (m >= n)
            {
                MessageBox.Show("Сообщение слишком длинное для текущего ключа!");
                return;
            }
            BigInteger c = BigInteger.ModPow(m, 2, n);
            tbEncrypted.Text = c.ToString();
        }

        private void BtnDecryptText_Click(object sender, EventArgs e)
        {
            if (p == 0 || q == 0)
            {
                MessageBox.Show("Сначала сгенерируйте ключи!");
                return;
            }

            if (!BigInteger.TryParse(tbEncrypted.Text, out BigInteger c))
            {
                MessageBox.Show("Неверный формат зашифрованного текста!");
                return;
            }

            string message = RabinDecrypt(c);
            tbDecrypted.Text = message;
        }

        private void BtnEncryptFile_Click(object sender, EventArgs e)
        {
            if (n == 0)
            {
                MessageBox.Show("Сначала сгенерируйте ключи!");
                return;
            }

            OpenFileDialog ofd = new OpenFileDialog();
            if (ofd.ShowDialog() == DialogResult.OK)
            {
                string text = File.ReadAllText(ofd.FileName, Encoding.UTF8);
                byte[] bytes = Encoding.UTF8.GetBytes(text);
                byte[] padded = AddPadding(bytes);
                BigInteger m = ToPositiveBigInteger(padded);
                if (m >= n)
                {
                    MessageBox.Show("Файл слишком большой для текущего ключа!");
                    return;
                }
                BigInteger c = BigInteger.ModPow(m, 2, n);
                File.WriteAllText(ofd.FileName + ".enc", c.ToString(), Encoding.UTF8); 
                MessageBox.Show("Файл зашифрован!");
            }
        }

        private void BtnDecryptFile_Click(object sender, EventArgs e)
        {
            if (p == 0 || q == 0)
            {
                MessageBox.Show("Сначала сгенерируйте ключи!");
                return;
            }

            OpenFileDialog ofd = new OpenFileDialog();
            if (ofd.ShowDialog() == DialogResult.OK)
            {
                string cipherText = File.ReadAllText(ofd.FileName, Encoding.UTF8);
                if (!BigInteger.TryParse(cipherText, out BigInteger c))
                {
                    MessageBox.Show("Неверный формат зашифрованного файла!");
                    return;
                }

                string message = RabinDecrypt(c);
                File.WriteAllText(ofd.FileName + ".dec", message, Encoding.UTF8); 
                MessageBox.Show("Файл расшифрован!");
            }
        }

        private string RabinDecrypt(BigInteger c)
        {
            BigInteger mp = BigInteger.ModPow(c, (p + 1) / 4, p);
            BigInteger mq = BigInteger.ModPow(c, (q + 1) / 4, q);

            BigInteger yp = ModInverse(p, q);
            BigInteger yq = ModInverse(q, p);

            BigInteger r = (yp * p * mq + yq * q * mp) % n;
            BigInteger s = (yp * p * mq - yq * q * mp) % n;

            BigInteger[] roots = new BigInteger[4];
            roots[0] = r % n;
            roots[1] = (n - r) % n;
            roots[2] = s % n;
            roots[3] = (n - s) % n;

            //  найти правильный корень по padding
            foreach (var root in roots)
            {
                byte[] bytes = root.ToByteArray();
                byte[] data = RemovePadding(bytes);
                if (data != null)
                {
                    try
                    {
                        return Encoding.UTF8.GetString(data);
                    }
                    catch { }
                }
            }

            // выводим все варианты  если не нашли
            StringBuilder sb = new StringBuilder("Не удалось определить правильный текст. Возможные варианты:\n");
            for (int i = 0; i < roots.Length; i++)
            {
                byte[] bytes = roots[i].ToByteArray();
                int lastNonZero = bytes.Length - 1;
                while (lastNonZero >= 0 && bytes[lastNonZero] == 0) lastNonZero--;
                if (lastNonZero < bytes.Length - 1)
                    Array.Resize(ref bytes, lastNonZero + 1);

                string text;
                try
                {
                    text = Encoding.UTF8.GetString(bytes);
                }
                catch
                {
                    text = "[ошибка преобразования]";
                }

                sb.AppendLine($"Корень {i + 1}: {text}");
            }

            return sb.ToString();
        }

        private BigInteger ModInverse(BigInteger a, BigInteger m)
        {
            BigInteger m0 = m, t, qq;
            BigInteger x0 = 0, x1 = 1;

            if (m == 1) return 0;

            while (a > 1)
            {
                qq = a / m;
                t = m;
                m = a % m; a = t;
                t = x0;
                x0 = x1 - qq * x0;
                x1 = t;
            }

            if (x1 < 0) x1 += m0;
            return x1;
        }

        private byte[] AddPadding(byte[] data)
        {
            if (data.Length > 65535)
                throw new Exception("Данные слишком длинные");

            ushort len = (ushort)data.Length;
            byte[] lenBytes = BitConverter.GetBytes(len); 
            byte randByte = (byte)new Random().Next(256);
            byte[] padded = lenBytes.Concat(new byte[] { randByte }).Concat(data).ToArray();
            return padded;
        }

        private byte[] RemovePadding(byte[] padded)
        {
            if (padded.Length > 0 && padded[padded.Length - 1] == 0)
            {
                padded = padded.Take(padded.Length - 1).ToArray();
            }

            if (padded.Length < 3) return null;

            ushort length = BitConverter.ToUInt16(padded, 0);
            if (padded.Length != length + 3) return null;

            byte[] data = new byte[length];
            Array.Copy(padded, 3, data, 0, length);
            return data;
        }

        private BigInteger ToPositiveBigInteger(byte[] value)
        {
            byte[] temp = value;
            if (value.Length > 0 && (value[value.Length - 1] & 0x80) != 0)
            {
                temp = new byte[value.Length + 1];
                Array.Copy(value, temp, value.Length);
            }
            return new BigInteger(temp);
        }

        private static BigInteger GeneratePrime(int bitLength)
        {
            BigInteger three = 3;
            BigInteger four = 4;
            while (true)
            {
                byte[] bytes = new byte[(bitLength + 7) / 8];
                PrimeExtensions.Gen.NextBytes(bytes);
                bytes[0] |= 1; 
                bytes[bytes.Length - 1] |= 0x80; 
                BigInteger candidate = new BigInteger(bytes.Concat(new byte[] { 0 }).ToArray());
                if (candidate.IsProbablyPrime(20) && candidate % four == three)
                    return candidate;
            }
        }
    }
}