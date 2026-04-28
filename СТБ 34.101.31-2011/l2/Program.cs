using System;
using System.IO;
using System.Windows.Forms;
using System.Security;
using System.Text.RegularExpressions;
using System.Security.Cryptography;

namespace BeltCipherApp
{
    public partial class MainForm : Form
    {
        public MainForm()
        {
            this.Text = "Шифр Белт - СТБ 34.101.31-2011";
            this.Size = new System.Drawing.Size(600, 400);

            Label lblInput = new Label { Text = "Файл:", Location = new System.Drawing.Point(10, 10) };
            TextBox txtInput = new TextBox { Location = new System.Drawing.Point(100, 10), Width = 400 };
            Button btnBrowseInput = new Button { Text = "Обзор", Location = new System.Drawing.Point(510, 10) };
            btnBrowseInput.Click += (s, e) => {
                OpenFileDialog ofd = new OpenFileDialog();
                if (ofd.ShowDialog() == DialogResult.OK) txtInput.Text = ofd.FileName;
            };

            Label lblKey = new Label { Text = "Ключ (64 hex символа):", Location = new System.Drawing.Point(10, 40) };
            TextBox txtKey = new TextBox { Location = new System.Drawing.Point(150, 40), Width = 300 };
            Button btnGenerateKey = new Button { Text = "Сгенерировать ключ", Location = new System.Drawing.Point(460, 40), Width = 120 };
            btnGenerateKey.Click += (s, e) => {
                byte[] key = new byte[32];
                using (var rng = RandomNumberGenerator.Create())
                {
                    rng.GetBytes(key);
                }
                txtKey.Text = BitConverter.ToString(key).Replace("-", "");
            };

            Label lblIV = new Label { Text = "IV (32 hex символа для CFB):", Location = new System.Drawing.Point(10, 70) };
            TextBox txtIV = new TextBox { Location = new System.Drawing.Point(200, 70), Width = 300 };
            Button btnGenerateIV = new Button { Text = "Сгенерировать IV", Location = new System.Drawing.Point(510, 70), Width = 120 };
            btnGenerateIV.Click += (s, e) => {
                byte[] iv = new byte[16];
                using (var rng = RandomNumberGenerator.Create())
                {
                    rng.GetBytes(iv);
                }
                txtIV.Text = BitConverter.ToString(iv).Replace("-", "");
            };

            GroupBox grpMode = new GroupBox { Text = "Режим", Location = new System.Drawing.Point(10, 100), Size = new System.Drawing.Size(200, 80) };
            RadioButton rbECB = new RadioButton { Text = "Простая замена (ECB)", Location = new System.Drawing.Point(10, 20), Checked = true };
            RadioButton rbCFB = new RadioButton { Text = "Гаммирование с ОС (CFB)", Location = new System.Drawing.Point(10, 50) };
            grpMode.Controls.Add(rbECB);
            grpMode.Controls.Add(rbCFB);

            GroupBox grpAction = new GroupBox { Text = "Действие", Location = new System.Drawing.Point(220, 100), Size = new System.Drawing.Size(200, 80) };
            RadioButton rbEncrypt = new RadioButton { Text = "Зашифровать", Location = new System.Drawing.Point(10, 20), Checked = true };
            RadioButton rbDecrypt = new RadioButton { Text = "Расшифровать", Location = new System.Drawing.Point(10, 50) };
            grpAction.Controls.Add(rbEncrypt);
            grpAction.Controls.Add(rbDecrypt);

            Button btnRun = new Button { Text = "Выполнить", Location = new System.Drawing.Point(10, 190), Width = 570 };
            btnRun.Click += (s, e) => {
                try
                {
                    if (string.IsNullOrEmpty(txtInput.Text))
                        throw new Exception("Выберите файл!");
                    byte[] key = HexStringToByteArray(txtKey.Text);
                    if (key.Length != 32) throw new Exception("Ключ должен быть 256 бит (64 hex символа)");
                    byte[] iv = null;
                    if (rbCFB.Checked)
                    {
                        iv = HexStringToByteArray(txtIV.Text);
                        if (iv.Length != 16) throw new Exception("IV должен быть 128 бит (32 hex символа)");
                    }
                    byte[] data = File.ReadAllBytes(txtInput.Text);
                    byte[] result;
                    if (rbECB.Checked)
                    {
                        if (rbEncrypt.Checked)
                            result = BeltCipher.EncryptECB(data, key);
                        else
                            result = BeltCipher.DecryptECB(data, key);
                    }
                    else
                    {
                        if (rbEncrypt.Checked)
                            result = BeltCipher.EncryptCFB(data, key, iv);
                        else
                            result = BeltCipher.DecryptCFB(data, key, iv);
                    }
                    File.WriteAllBytes(txtInput.Text, result);
                    MessageBox.Show("Операция успешно выполнена!", "Успех");
                }
                catch (Exception ex)
                {
                    MessageBox.Show($"Ошибка: {ex.Message}", "Ошибка");
                }
            };

            this.Controls.Add(lblInput); this.Controls.Add(txtInput); this.Controls.Add(btnBrowseInput);
            this.Controls.Add(lblKey); this.Controls.Add(txtKey); this.Controls.Add(btnGenerateKey);
            this.Controls.Add(lblIV); this.Controls.Add(txtIV); this.Controls.Add(btnGenerateIV);
            this.Controls.Add(grpMode); this.Controls.Add(grpAction);
            this.Controls.Add(btnRun);

            Label lblStatus = new Label { Text = "Готово", Location = new System.Drawing.Point(10, 230), Width = 570 };
            this.Controls.Add(lblStatus);
        }

        private byte[] HexStringToByteArray(string hex)
        {
            hex = Regex.Replace(hex, "[^0-9A-Fa-f]", "");
            if (hex.Length % 2 != 0) throw new Exception("Неверный формат hex строки");
            byte[] bytes = new byte[hex.Length / 2];
            for (int i = 0; i < hex.Length; i += 2)
            {
                bytes[i / 2] = Convert.ToByte(hex.Substring(i, 2), 16);
            }
            return bytes;
        }
    }

    public class BeltCipher
    {
        private static readonly byte[] sbox = new byte[256] {
            0xB1, 0x94, 0xBA, 0xC8, 0x0A, 0x08, 0xF5, 0x3B, 0x36, 0x6D, 0x00, 0x8E, 0x58, 0x4A, 0x5D, 0xE4,
            0x85, 0x04, 0xFA, 0x9D, 0x1B, 0xB6, 0xC7, 0xAC, 0x25, 0x2E, 0x72, 0xC2, 0x02, 0xFD, 0xCE, 0x0D,
            0x5B, 0xE3, 0xD6, 0x12, 0x17, 0xB9, 0x61, 0x81, 0xFE, 0x67, 0x86, 0xAD, 0x71, 0x6B, 0x89, 0x0B,
            0x5C, 0xB0, 0xC0, 0xFF, 0x33, 0xC3, 0x56, 0xB8, 0x35, 0xC4, 0x05, 0xAE, 0xD8, 0xE0, 0x7F, 0x99,
            0xE1, 0x2B, 0xDC, 0x1A, 0xE2, 0x82, 0x57, 0xEC, 0x70, 0x3F, 0xCC, 0xF0, 0x95, 0xEE, 0x8D, 0xF1,
            0xC1, 0xAB, 0x76, 0x38, 0x9F, 0xE6, 0x78, 0xCA, 0xF7, 0xC6, 0xF8, 0x60, 0xD5, 0xBB, 0x9C, 0x4F,
            0xF3, 0x3C, 0x65, 0x7B, 0x63, 0x7C, 0x30, 0x6A, 0xDD, 0x4E, 0xA7, 0x79, 0x9E, 0xB2, 0x3D, 0x31,
            0x3E, 0x98, 0xB5, 0x6E, 0x27, 0xD3, 0xBC, 0xCF, 0x59, 0x1E, 0x18, 0x1F, 0x4C, 0x5A, 0xB7, 0x93,
            0xE9, 0xDE, 0xE7, 0x2C, 0x8F, 0x0C, 0x0F, 0xA6, 0x2D, 0xDB, 0x49, 0xF4, 0x6F, 0x73, 0x96, 0x47,
            0x06, 0x07, 0x53, 0x16, 0xED, 0x24, 0x7A, 0x37, 0x39, 0xCB, 0xA3, 0x83, 0x03, 0xA9, 0x8B, 0xF6,
            0x92, 0xBD, 0x9B, 0x1C, 0xE5, 0xD1, 0x41, 0x01, 0x54, 0x45, 0xFB, 0xC9, 0x5E, 0x4D, 0x0E, 0xF2,
            0x68, 0x20, 0x80, 0xAA, 0x22, 0x7D, 0x64, 0x2F, 0x26, 0x87, 0xF9, 0x34, 0x90, 0x40, 0x55, 0x11,
            0xBE, 0x32, 0x97, 0x13, 0x43, 0xFC, 0x9A, 0x48, 0xA0, 0x2A, 0x88, 0x5F, 0x19, 0x4B, 0x09, 0xA1,
            0x7E, 0xCD, 0xA4, 0xD0, 0x15, 0x44, 0xAF, 0x8C, 0xA5, 0x84, 0x50, 0xBF, 0x66, 0xD2, 0xE8, 0x8A,
            0xA2, 0xD7, 0x46, 0x52, 0x42, 0xA8, 0xDF, 0xB3, 0x69, 0x74, 0xC5, 0x51, 0xEB, 0x23, 0x29, 0x21,
            0xD4, 0xEF, 0xD9, 0xB4, 0x3A, 0x62, 0x28, 0x75, 0x91, 0x14, 0x10, 0xEA, 0x77, 0x6C, 0xDA, 0x1D
        };

        private static uint RotLeft(uint x, int r)
        {
            return (x << r) | (x >> (32 - r));
        }

        private static uint G(uint a, int r)
        {
            byte low = (byte)(a & 0xFF);
            byte sub = sbox[low];
            uint temp = ((uint)sub << 24) | (a >> 8);
            return RotLeft(temp, r);
        }

        private static uint ToUInt32BE(byte[] bytes, int offset)
        {
            return ((uint)bytes[offset] << 24) | ((uint)bytes[offset + 1] << 16) | ((uint)bytes[offset + 2] << 8) | bytes[offset + 3];
        }

        private static void UInt32ToBE(uint value, byte[] bytes, int offset)
        {
            bytes[offset] = (byte)(value >> 24);
            bytes[offset + 1] = (byte)(value >> 16);
            bytes[offset + 2] = (byte)(value >> 8);
            bytes[offset + 3] = (byte)value;
        }

        private static byte[] EncryptBlock(byte[] block, byte[] keyBytes)
        {
            uint a = ToUInt32BE(block, 0);
            uint b = ToUInt32BE(block, 4);
            uint c = ToUInt32BE(block, 8);
            uint d = ToUInt32BE(block, 12);

            uint[] theta = new uint[8];
            for (int i = 0; i < 8; i++)
            {
                theta[i] = ToUInt32BE(keyBytes, i * 4);
            }

            uint[] K = new uint[57];
            for (int j = 1; j <= 56; j++)
            {
                K[j] = theta[(j - 1) % 8];
            }

            for (int i = 1; i <= 8; i++)
            {
                a += K[i];
                b ^= G(a, 5);
                c -= K[i + 8];
                d ^= G(c, 13);
                a ^= G(d, 21);
                b -= K[i + 16];
                c ^= G(b, 29);
                d += K[i + 24];

                uint tempA = a;
                uint tempB = b;
                uint tempC = c;
                uint tempD = d;

                a = tempB;
                b = tempD;
                c = tempA;
                d = tempC;
            }

            byte[] output = new byte[16];
            UInt32ToBE(a, output, 0);
            UInt32ToBE(b, output, 4);
            UInt32ToBE(c, output, 8);
            UInt32ToBE(d, output, 12);
            return output;
        }

        private static byte[] DecryptBlock(byte[] block, byte[] keyBytes)
        {
            uint a = ToUInt32BE(block, 0);
            uint b = ToUInt32BE(block, 4);
            uint c = ToUInt32BE(block, 8);
            uint d = ToUInt32BE(block, 12);

            uint[] theta = new uint[8];
            for (int i = 0; i < 8; i++)
            {
                theta[i] = ToUInt32BE(keyBytes, i * 4);
            }

            uint[] K = new uint[57];
            for (int j = 1; j <= 56; j++)
            {
                K[j] = theta[(j - 1) % 8];
            }

            for (int i = 8; i >= 1; i--)
            {
                uint tempA = a;
                uint tempB = b;
                uint tempC = c;
                uint tempD = d;

                a = tempC;
                b = tempA;
                c = tempD;
                d = tempB;

                d -= K[i + 24];
                c ^= G(b, 29);
                b += K[i + 16];
                a ^= G(d, 21);
                d ^= G(c, 13);
                c += K[i + 8];
                b ^= G(a, 5);
                a -= K[i];
            }

            byte[] output = new byte[16];
            UInt32ToBE(a, output, 0);
            UInt32ToBE(b, output, 4);
            UInt32ToBE(c, output, 8);
            UInt32ToBE(d, output, 12);
            return output;
        }

        public static byte[] EncryptECB(byte[] data, byte[] key)
        {
            int blockSize = 16;
            int paddingLength = blockSize - (data.Length % blockSize);
            byte[] paddedData = new byte[data.Length + paddingLength];
            Array.Copy(data, paddedData, data.Length);
            for (int i = 0; i < paddingLength; i++)
            {
                paddedData[data.Length + i] = (byte)paddingLength;
            }

            for (int i = 0; i < paddedData.Length; i += blockSize)
            {
                byte[] block = new byte[blockSize];
                Array.Copy(paddedData, i, block, 0, blockSize);
                byte[] encryptedBlock = EncryptBlock(block, key);
                Array.Copy(encryptedBlock, 0, paddedData, i, blockSize);
            }

            return paddedData;
        }

        public static byte[] DecryptECB(byte[] data, byte[] key)
        {
            if (data.Length % 16 != 0) throw new Exception("Длина данных должна быть кратна 16 для расшифровки ECB");

            byte[] decryptedData = new byte[data.Length];
            for (int i = 0; i < data.Length; i += 16)
            {
                byte[] block = new byte[16];
                Array.Copy(data, i, block, 0, 16);
                byte[] decryptedBlock = DecryptBlock(block, key);
                Array.Copy(decryptedBlock, 0, decryptedData, i, 16);
            }

            byte padding = decryptedData[decryptedData.Length - 1];
            if (padding < 1 || padding > 16) throw new Exception("Неверное заполнение");
            for (int i = 0; i < padding; i++)
            {
                if (decryptedData[decryptedData.Length - 1 - i] != padding) throw new Exception("Неверное заполнение");
            }

            byte[] result = new byte[decryptedData.Length - padding];
            Array.Copy(decryptedData, 0, result, 0, result.Length);
            return result;
        }

        public static byte[] EncryptCFB(byte[] data, byte[] key, byte[] iv)
        {
            byte[] output = new byte[data.Length];
            byte[] previous = (byte[])iv.Clone();
            int pos = 0;
            while (pos < data.Length)
            {
                byte[] gamma = EncryptBlock(previous, key);
                int len = Math.Min(16, data.Length - pos);
                for (int k = 0; k < len; k++)
                {
                    output[pos + k] = (byte)(data[pos + k] ^ gamma[k]);
                }
                if (len == 16)
                {
                    previous = new byte[16];
                    Array.Copy(output, pos, previous, 0, 16);
                }
                pos += len;
            }
            return output;
        }

        public static byte[] DecryptCFB(byte[] data, byte[] key, byte[] iv)
        {
            byte[] output = new byte[data.Length];
            byte[] previous = (byte[])iv.Clone();
            int pos = 0;
            while (pos < data.Length)
            {
                byte[] gamma = EncryptBlock(previous, key);
                int len = Math.Min(16, data.Length - pos);
                for (int k = 0; k < len; k++)
                {
                    output[pos + k] = (byte)(data[pos + k] ^ gamma[k]);
                }
                if (len == 16)
                {
                    previous = new byte[16];
                    Array.Copy(data, pos, previous, 0, 16);
                }
                pos += len;
            }
            return output;
        }
    }

    static class Program
    {
        [STAThread]
        static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm());
        }
    }
}
