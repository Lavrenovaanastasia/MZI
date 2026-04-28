using System;
using System.IO;
using System.Text;
using System.Windows.Forms;
using System.Security.Cryptography;
using System.Drawing;

namespace Gost28147WinForms
{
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

    public class MainForm : Form
    {
        TextBox txtKey, txtPlain, txtCipher;
        Button btnGenKey, btnEncryptFile, btnDecryptFile, btnEncryptText, btnDecryptText;
        ComboBox cbMode;
        ProgressBar progress;
        Label lblStatus;
        RichTextBox txtLog;
        OpenFileDialog ofd;
        GostCipher gost;

        public MainForm()
        {
            Text = "ГОСТ 28147-89 — Шифратор (WinForms)";
            Width = 1000;
            Height = 650;
            StartPosition = FormStartPosition.CenterScreen;
            Icon = SystemIcons.Shield;

            gost = new GostCipher();

            BuildUI();
        }

        void BuildUI()
        {
            int margin = 10;
            int leftW = 320;

            Panel left = new Panel { Left = margin, Top = margin, Width = leftW, Height = ClientSize.Height - 2 * margin, Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left };
            Controls.Add(left);

            int y = 10;

            Label l = new Label { Left = 8, Top = y, Text = "Ключ (hex, 64 символа):", Width = leftW - 20 };
            left.Controls.Add(l); y += 20;

            txtKey = new TextBox { Left = 8, Top = y, Width = leftW - 20 };
            txtKey.Text = gost.DefaultKeyHex;
            left.Controls.Add(txtKey); y += 28;

            btnGenKey = new Button { Left = 8, Top = y, Width = leftW - 20, Text = "Сгенерировать ключ" };
            btnGenKey.Click += BtnGenKey_Click;
            left.Controls.Add(btnGenKey);
            y += 36;

            l = new Label { Left = 8, Top = y, Text = "Режим работы:", Width = 150 };
            left.Controls.Add(l);
            cbMode = new ComboBox { Left = 8, Top = y + 18, Width = leftW - 20, DropDownStyle = ComboBoxStyle.DropDownList };
            cbMode.Items.AddRange(new string[] { "ECB (Простая замена)", "CTR (Гаммирование)", "CFB-64 (Гаммирование с обратной связью)" });
            cbMode.SelectedIndex = 0;
            left.Controls.Add(cbMode);
            y += 60;

            btnEncryptFile = new Button { Left = 8, Top = y, Width = leftW - 20, Text = "Зашифровать файл" };
            btnEncryptFile.Click += BtnEncryptFile_Click;
            left.Controls.Add(btnEncryptFile); y += 36;

            btnDecryptFile = new Button { Left = 8, Top = y, Width = leftW - 20, Text = "Расшифровать файл" };
            btnDecryptFile.Click += BtnDecryptFile_Click;
            left.Controls.Add(btnDecryptFile); y += 40;

            l = new Label { Left = 8, Top = y, Text = "Текст для шифрования/расшифрования:" };
            left.Controls.Add(l); y += 20;

            txtPlain = new TextBox { Left = 8, Top = y, Width = leftW - 20, Height = 80, Multiline = true, ScrollBars = ScrollBars.Vertical };
            left.Controls.Add(txtPlain); y += 90;

            txtCipher = new TextBox { Left = 8, Top = y, Width = leftW - 20, Height = 80, Multiline = true, ScrollBars = ScrollBars.Vertical };
            left.Controls.Add(txtCipher); y += 90;

            btnEncryptText = new Button { Left = 8, Top = y, Width = (leftW - 30) / 2, Text = "Зашифровать текст" };
            btnEncryptText.Click += BtnEncryptText_Click;
            left.Controls.Add(btnEncryptText);

            btnDecryptText = new Button { Left = btnEncryptText.Right + 10, Top = y, Width = (leftW - 30) / 2, Text = "Расшифровать текст" };
            btnDecryptText.Click += BtnDecryptText_Click;
            left.Controls.Add(btnDecryptText); y += 50;

            progress = new ProgressBar { Left = 8, Top = y, Width = leftW - 20, Height = 22 };
            left.Controls.Add(progress);
            y += 30;

            lblStatus = new Label { Left = 8, Top = y, Width = leftW - 20, Text = "Готово" };
            left.Controls.Add(lblStatus);

            Panel right = new Panel { Left = leftW + margin * 2, Top = margin, Width = ClientSize.Width - leftW - 3 * margin, Height = ClientSize.Height - 2 * margin, Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right };
            Controls.Add(right);

            Label la = new Label { Left = 8, Top = 8, Text = "Лог / Превью:", Width = 300 };
            right.Controls.Add(la);

            txtLog = new RichTextBox { Left = 8, Top = 30, Width = right.Width - 16, Height = right.Height - 50, Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right, ReadOnly = true, Font = new Font("Consolas", 10) };
            right.Controls.Add(txtLog);

            ofd = new OpenFileDialog { CheckFileExists = true, Filter = "All files|*.*" };
        }

        private void BtnGenKey_Click(object sender, EventArgs e)
        {
            using (var rng = RandomNumberGenerator.Create())
            {
                byte[] k = new byte[32];
                rng.GetBytes(k);
                txtKey.Text = BitConverter.ToString(k).Replace("-", "").ToUpperInvariant();
                Log("Сгенерирован новый ключ.");
                DisplayKeyParts(k);
            }
        }

        private void DisplayKeyParts(byte[] k)
        {
            StringBuilder sb = new StringBuilder();
            sb.AppendLine("Разбивка ключа на 8 подключей (32 бита):");
            for (int i = 0; i < 8; i++)
            {
                uint part = BitConverter.ToUInt32(k, i * 4);
                sb.AppendLine($"K{i} = 0x{part:X8}");
            }
            Log(sb.ToString());
        }

        private bool TryParseKey(out uint[] keys)
        {
            keys = new uint[8];
            try
            {
                string hex = txtKey.Text.Trim();
                if (hex.Length != 64) throw new Exception();
                byte[] kb = new byte[32];
                for (int i = 0; i < 32; i++)
                    kb[i] = Convert.ToByte(hex.Substring(i * 2, 2), 16);
                for (int i = 0; i < 8; i++)
                    keys[i] = BitConverter.ToUInt32(kb, i * 4);
                DisplayKeyParts(kb);
                return true;
            }
            catch
            {
                MessageBox.Show("Некорректный ключ. Должно быть 64 hex символа (256 бит).", "Ошибка", MessageBoxButtons.OK, MessageBoxIcon.Error);
                return false;
            }
        }

        private void BtnEncryptFile_Click(object sender, EventArgs e)
        {
            if (!TryParseKey(out uint[] keys)) return;
            gost.SetKey(keys);

            using (OpenFileDialog ofd = new OpenFileDialog())
            {
                ofd.Filter = "Все файлы|*.*";
                if (ofd.ShowDialog() != DialogResult.OK) return;

                string inputPath = ofd.FileName;
                byte[] inputBytes = File.ReadAllBytes(inputPath);

                try
                {
                    var mode = (CipherMode)cbMode.SelectedIndex;
                    byte[] output = gost.EncryptBytes(inputBytes, mode);
                    File.WriteAllBytes(inputPath, output); // overwrite same file
                    ShowPreview(output, inputPath);
                    Log($"Файл зашифрован: {inputPath}");
                }
                catch (Exception ex)
                {
                    MessageBox.Show("Ошибка при шифровании: " + ex.Message, "Ошибка", MessageBoxButtons.OK, MessageBoxIcon.Error);
                    Log("Ошибка при шифровании: " + ex.ToString());
                }
            }
        }

        private void BtnDecryptFile_Click(object sender, EventArgs e)
        {
            if (!TryParseKey(out uint[] keys)) return;
            gost.SetKey(keys);

            using (OpenFileDialog ofd = new OpenFileDialog())
            {
                ofd.Filter = "Все файлы|*.*";
                if (ofd.ShowDialog() != DialogResult.OK) return;

                string inputPath = ofd.FileName;
                byte[] inputBytes = File.ReadAllBytes(inputPath);

                try
                {
                    byte[] output = gost.DecryptBytes(inputBytes);
                    File.WriteAllBytes(inputPath, output); // overwrite same file
                    ShowPreview(output, inputPath);
                    Log($"Файл расшифрован: {inputPath}");
                }
                catch (Exception ex)
                {
                    MessageBox.Show("Ошибка при расшифровке: " + ex.Message, "Ошибка", MessageBoxButtons.OK, MessageBoxIcon.Error);
                    Log("Ошибка при расшифровке: " + ex.ToString());
                }
            }
        }

        private void BtnEncryptText_Click(object sender, EventArgs e)
        {
            if (!TryParseKey(out uint[] keys)) return;
            gost.SetKey(keys);
            byte[] data = Encoding.UTF8.GetBytes(txtPlain.Text);
            // For quick text demo use CTR mode (stream) to keep lengths equal; we include header+iv
            byte[] enc = gost.EncryptBytes(data, CipherMode.CTR);
            txtCipher.Text = Convert.ToBase64String(enc);
            Log("Текст зашифрован (Base64).");
        }

        private void BtnDecryptText_Click(object sender, EventArgs e)
        {
            if (!TryParseKey(out uint[] keys)) return;
            gost.SetKey(keys);
            try
            {
                byte[] data = Convert.FromBase64String(txtCipher.Text);
                byte[] dec = gost.DecryptBytes(data);
                txtPlain.Text = Encoding.UTF8.GetString(dec);
                Log("Текст расшифрован.");
            }
            catch (Exception ex)
            {
                MessageBox.Show("Ошибка расшифровки текста. " + ex.Message, "Ошибка", MessageBoxButtons.OK, MessageBoxIcon.Error);
                Log("Ошибка расшифровки текста: " + ex.ToString());
            }
        }

        private void ShowPreview(byte[] data, string path)
        {
            txtLog.Clear();
            txtLog.AppendText($"Файл: {path}\nРазмер: {data.Length} байт\n\n");
            int len = Math.Min(data.Length, 256);
            txtLog.AppendText("HEX (первые 256 байт):\n");
            txtLog.AppendText(BitConverter.ToString(data, 0, len).Replace("-", " ") + "\n\n");
            txtLog.AppendText("Как текст (UTF-8):\n");
            try { txtLog.AppendText(Encoding.UTF8.GetString(data, 0, len)); } catch { txtLog.AppendText("[не текстовые данные]"); }
        }

        private void Log(string s) => txtLog.AppendText("\n" + s);
    }

    public enum CipherMode { ECB = 0, CTR = 1, CFB = 2 }

    public class GostCipher
    {
        private uint[] key = new uint[8];
        public string DefaultKeyHex = "00112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEEFF";
        private const string Magic = "GOST89"; // 6 bytes header

        private byte[,] sbox =
        {
            {4,10,9,2,13,8,0,14,6,11,1,12,7,15,5,3},
            {14,11,4,12,6,13,15,10,2,3,8,1,0,7,5,9},
            {5,8,1,13,10,3,4,2,14,15,12,7,6,0,9,11},
            {7,13,10,1,0,8,9,15,14,4,6,12,11,2,5,3},
            {6,12,7,1,5,15,13,8,4,10,9,14,0,3,11,2},
            {4,11,10,0,7,2,1,13,3,6,8,5,9,12,15,14},
            {13,11,4,1,3,15,5,9,0,10,14,7,6,8,2,12},
            {1,15,13,0,5,7,10,4,9,2,3,14,6,11,8,12}
        };

        public void SetKey(uint[] k)
        {
            if (k == null || k.Length != 8) throw new ArgumentException("Key must be 8 uints");
            Array.Copy(k, key, 8);
        }

        // EncryptBytes: write header + mode + [iv if stream] + payload
        public byte[] EncryptBytes(byte[] data, CipherMode mode)
        {
            if (mode == CipherMode.ECB)
            {
                // PKCS#7 padding to 8 bytes
                int pad = 8 - (data.Length % 8);
                if (pad == 0) pad = 8;
                byte[] padded = new byte[data.Length + pad];
                Array.Copy(data, padded, data.Length);
                for (int i = data.Length; i < padded.Length; i++) padded[i] = (byte)pad;

                using (var ms = new MemoryStream())
                {
                    ms.Write(Encoding.ASCII.GetBytes(Magic), 0, Magic.Length);
                    ms.WriteByte((byte)mode);
                    for (int i = 0; i < padded.Length; i += 8)
                    {
                        ulong block = ToUlong(padded, i, 8);
                        ulong enc = EncryptBlock(block);
                        byte[] b = BitConverter.GetBytes(enc);
                        ms.Write(b, 0, 8);
                    }
                    return ms.ToArray();
                }
            }
            else
            {
                // CTR or CFB: generate IV
                byte[] iv = new byte[8];
                using (var rng = RandomNumberGenerator.Create()) rng.GetBytes(iv);

                using (var ms = new MemoryStream())
                {
                    ms.Write(Encoding.ASCII.GetBytes(Magic), 0, Magic.Length);
                    ms.WriteByte((byte)mode);
                    ms.Write(iv, 0, iv.Length);

                    if (mode == CipherMode.CTR)
                    {
                        ulong counter = ToUlong(iv, 0, 8);
                        int pos = 0;
                        while (pos < data.Length)
                        {
                            ulong gamma = EncryptBlock(counter);
                            byte[] gb = BitConverter.GetBytes(gamma);
                            int take = Math.Min(8, data.Length - pos);
                            for (int i = 0; i < take; i++) ms.WriteByte((byte)(data[pos + i] ^ gb[i]));
                            pos += take;
                            counter++;
                        }
                    }
                    else // CFB-64
                    {
                        byte[] reg = new byte[8];
                        Array.Copy(iv, reg, 8);
                        int pos = 0;
                        while (pos < data.Length)
                        {
                            ulong encReg = EncryptBlock(ToUlong(reg, 0, 8));
                            byte[] gb = BitConverter.GetBytes(encReg);
                            int take = Math.Min(8, data.Length - pos);
                            byte[] cipherBlock = new byte[take];
                            for (int i = 0; i < take; i++)
                            {
                                cipherBlock[i] = (byte)(data[pos + i] ^ gb[i]);
                                ms.WriteByte(cipherBlock[i]);
                            }
                            // update reg: shift left by 'take' and append cipherBlock
                            if (take == 8) Array.Copy(cipherBlock, 0, reg, 0, 8);
                            else
                            {
                                int shift = take;
                                for (int i = 0; i < 8 - shift; i++) reg[i] = reg[i + shift];
                                for (int i = 0; i < shift; i++) reg[8 - shift + i] = cipherBlock[i];
                            }
                            pos += take;
                        }
                    }
                    return ms.ToArray();
                }
            }
        }

        // DecryptBytes: parse header, mode, iv if present, then decrypt
        public byte[] DecryptBytes(byte[] payload)
        {
            if (payload == null || payload.Length == 0) return new byte[0];
            int idx = 0;
            if (payload.Length < Magic.Length + 1) throw new ArgumentException("Файл слишком короткий или не в формате GOST89.");
            string magic = Encoding.ASCII.GetString(payload, 0, Magic.Length);
            if (magic != Magic) throw new ArgumentException("Неверный формат файла (отсутствует заголовок GOST89).");
            idx += Magic.Length;
            CipherMode mode = (CipherMode)payload[idx++];
            if (mode == CipherMode.ECB)
            {
                int dataLen = payload.Length - idx;
                if (dataLen % 8 != 0) throw new ArgumentException("Некорректная длина для ECB (должна быть кратна 8).");
                byte[] all = new byte[dataLen];
                for (int i = 0; i < dataLen; i += 8)
                {
                    ulong block = ToUlong(payload, idx + i, 8);
                    ulong dec = DecryptBlock(block);
                    byte[] b = BitConverter.GetBytes(dec);
                    Array.Copy(b, 0, all, i, 8);
                }
                // remove PKCS#7 padding
                if (all.Length == 0) return all;
                int pad = all[all.Length - 1];
                if (pad <= 0 || pad > 8) throw new ArgumentException("Некорректный паддинг при расшифровке ECB.");
                for (int i = all.Length - pad; i < all.Length; i++) if (all[i] != pad) throw new ArgumentException("Некорректный паддинг при расшифровке ECB.");
                byte[] res = new byte[all.Length - pad];
                Array.Copy(all, 0, res, 0, res.Length);
                return res;
            }
            else
            {
                if (payload.Length < idx + 8) throw new ArgumentException("Отсутствует IV в заголовке.");
                byte[] iv = new byte[8];
                Array.Copy(payload, idx, iv, 0, 8);
                idx += 8;
                if (mode == CipherMode.CTR)
                {
                    ulong counter = ToUlong(iv, 0, 8);
                    int pos = idx;
                    using (var ms = new MemoryStream())
                    {
                        while (pos < payload.Length)
                        {
                            ulong gamma = EncryptBlock(counter);
                            byte[] gb = BitConverter.GetBytes(gamma);
                            int take = Math.Min(8, payload.Length - pos);
                            for (int i = 0; i < take; i++) ms.WriteByte((byte)(payload[pos + i] ^ gb[i]));
                            pos += take;
                            counter++;
                        }
                        return ms.ToArray();
                    }
                }
                else // CFB-64 decryption
                {
                    byte[] reg = new byte[8];
                    Array.Copy(iv, reg, 8);
                    int pos = idx;
                    using (var ms = new MemoryStream())
                    {
                        while (pos < payload.Length)
                        {
                            ulong encReg = EncryptBlock(ToUlong(reg, 0, 8));
                            byte[] gb = BitConverter.GetBytes(encReg);
                            int take = Math.Min(8, payload.Length - pos);
                            byte[] cipherBlock = new byte[take];
                            Array.Copy(payload, pos, cipherBlock, 0, take);
                            byte[] plain = new byte[take];
                            for (int i = 0; i < take; i++) plain[i] = (byte)(cipherBlock[i] ^ gb[i]);
                            ms.Write(plain, 0, plain.Length);
                            // update reg with ciphertext (not plaintext)
                            if (take == 8) Array.Copy(cipherBlock, 0, reg, 0, 8);
                            else
                            {
                                int shift = take;
                                for (int i = 0; i < 8 - shift; i++) reg[i] = reg[i + shift];
                                for (int i = 0; i < shift; i++) reg[8 - shift + i] = cipherBlock[i];
                            }
                            pos += take;
                        }
                        return ms.ToArray();
                    }
                }
            }
        }

        // ---------------- core round function ----------------
        private uint F(uint a, uint k)
        {
            unchecked
            {
                uint x = a + k;
                uint res = 0;
                for (int i = 0; i < 8; i++)
                {
                    int si = (int)((x >> (i * 4)) & 0xF);
                    res |= (uint)(sbox[i, si] << (i * 4));
                }
                return (res << 11) | (res >> (32 - 11));
            }
        }

        // ---------------- block encryption/decryption ----------------
        private ulong EncryptBlock(ulong block)
        {
            // treat low 32 bits as n1, high 32 bits as n2 (little-endian block composition)
            uint n1 = (uint)(block & 0xFFFFFFFF);
            uint n2 = (uint)(block >> 32);

            for (int i = 0; i < 32; i++)
            {
                uint ki = (i < 24) ? key[i % 8] : key[7 - (i % 8)];
                uint tmp = n1;
                n1 = n2 ^ F(n1, ki);
                n2 = tmp;
            }

            return ((ulong)n1 << 32) | n2;
        }

        private ulong DecryptBlock(ulong block)
        {
            uint n1 = (uint)(block & 0xFFFFFFFF);
            uint n2 = (uint)(block >> 32);

            for (int i = 31; i >= 0; i--)
            {
                uint ki = (i < 24) ? key[i % 8] : key[7 - (i % 8)];
                uint tmp = n1;
                n1 = n2 ^ F(n1, ki);
                n2 = tmp;
            }

            return ((ulong)n1 << 32) | n2;
        }

        // ---------------- helpers ----------------
        // compose little-endian ulong out of up to n bytes starting at offset
        private static ulong ToUlong(byte[] data, int offset, int n)
        {
            ulong v = 0;
            for (int i = 0; i < n && offset + i < data.Length && i < 8; i++)
                v |= ((ulong)data[offset + i]) << (8 * i);
            return v;
        }
    }
}
