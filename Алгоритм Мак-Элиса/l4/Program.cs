using System;
using System.Windows.Forms;
using System.IO;
using System.Collections;
using System.Drawing;
using System.Linq;
using System.Collections.Generic;
using System.Text;

static class Program
{
    [STAThread]
    static void Main()
    {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new McElieceForm());
    }
}

public class McElieceForm : Form
{
    Button btnGenerate, btnSelect, btnEncrypt, btnDecrypt;
    TextBox txtFile;
    Label lblStatus;
    private McElieceCrypto crypto;

    public McElieceForm()
    {
        this.Text = "Криптосистема Мак-Элиса — лабораторная";
        this.Size = new Size(640, 380);

        btnGenerate = new Button { Text = "Сгенерировать ключи", Location = new Point(10, 10), Width = 240 };
        btnGenerate.Click += BtnGenerate_Click;

        btnSelect = new Button { Text = "Выбрать файл", Location = new Point(260, 10), Width = 160 };
        btnSelect.Click += BtnSelect_Click;

        btnEncrypt = new Button { Text = "Зашифровать", Location = new Point(10, 50), Width = 240 };
        btnEncrypt.Click += BtnEncrypt_Click;

        btnDecrypt = new Button { Text = "Расшифровать", Location = new Point(260, 50), Width = 240 };
        btnDecrypt.Click += BtnDecrypt_Click;

        txtFile = new TextBox { Location = new Point(10, 100), Width = 600 };

        lblStatus = new Label { Location = new Point(10, 140), Width = 600, Height = 200, AutoSize = false };

        this.Controls.Add(btnGenerate);
        this.Controls.Add(btnSelect);
        this.Controls.Add(btnEncrypt);
        this.Controls.Add(btnDecrypt);
        this.Controls.Add(txtFile);
        this.Controls.Add(lblStatus);

        crypto = new McElieceCrypto();
        lblStatus.Text = "Готово. Сначала сгенерируйте ключи.";
    }

    private void BtnGenerate_Click(object sender, EventArgs e)
    {
        crypto.GenerateKeys();
        StringBuilder sb = new StringBuilder();
        sb.AppendLine("Процесс генерации ключей:");
        sb.AppendLine();
        sb.AppendLine($"Параметры системы: n = {crypto.N}, k = {crypto.K}, t = {crypto.T}");
        sb.AppendLine();
        sb.AppendLine("1) Выбран порождающий код G (исходная порождающая матрица):");
        sb.AppendLine(crypto.MatrixToString(crypto.G));
        sb.AppendLine("  - Это выбранный код (Hamming (7,4)).");
        sb.AppendLine();
        sb.AppendLine("2) Сгенерирована случайная невырожденная матрица S (k×k) — перемешивание строк:");
        sb.AppendLine(crypto.MatrixToString(crypto.S));
        sb.AppendLine("  - S применяется слева: S · G — меняет базис кодового пространства.");
        sb.AppendLine();
        sb.AppendLine("3) Выбрана случайная перестановочная матрица P (n×n) — перемешивание столбцов:");
        sb.AppendLine(crypto.MatrixToString(crypto.P));
        sb.AppendLine("  - Перестановка столбцов скрывает структуру исходного кода.");
        sb.AppendLine();
        sb.AppendLine("4) Вычислены обратные матрицы S⁻¹ и P⁻¹ (для дешифрования):");
        sb.AppendLine("S⁻¹:");
        sb.AppendLine(crypto.MatrixToString(crypto.Sinv));
        sb.AppendLine("P⁻¹:");
        sb.AppendLine(crypto.MatrixToString(crypto.Pinv));
        sb.AppendLine();
        sb.AppendLine("5) Открытый ключ G' = S · G · P (подставленная порождающая матрица):");
        sb.AppendLine(crypto.MatrixToString(crypto.Gprime));
        sb.AppendLine();
        sb.AppendLine("6) Открытый ключ (G', t) публикуется; секретный ключ — (S, G, P).");
        sb.AppendLine();
        sb.AppendLine("Перестановка P (в виде массива perm[i] = j, где i-ая строка имеет 1 в столбце j):");
        sb.AppendLine(crypto.PermutationToString(crypto.P));
        sb.AppendLine();

        var form = new KeyGenForm(sb.ToString());
        form.ShowDialog();
        lblStatus.Text = "Ключи сгенерированы и показаны в окне процесса генерации.";
    }

    private void BtnSelect_Click(object sender, EventArgs e)
    {
        OpenFileDialog ofd = new OpenFileDialog();
        if (ofd.ShowDialog() == DialogResult.OK)
        {
            txtFile.Text = ofd.FileName;
            lblStatus.Text = "Файл выбран: " + Path.GetFileName(ofd.FileName);
        }
    }

    private void BtnEncrypt_Click(object sender, EventArgs e)
    {
        if (string.IsNullOrEmpty(txtFile.Text))
        {
            MessageBox.Show("Выберите файл для шифрования.", "Ошибка", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return;
        }
        try
        {
            byte[] data = File.ReadAllBytes(txtFile.Text);
            byte[] encrypted = crypto.Encrypt(data);
            File.WriteAllBytes(txtFile.Text, encrypted); 
            lblStatus.Text = $"Файл зашифрован и перезаписан: {Path.GetFileName(txtFile.Text)}";
        }
        catch (Exception ex)
        {
            MessageBox.Show("Ошибка при шифровании: " + ex.Message, "Ошибка", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private void BtnDecrypt_Click(object sender, EventArgs e)
    {
        if (string.IsNullOrEmpty(txtFile.Text))
        {
            MessageBox.Show("Выберите файл для расшифровки.", "Ошибка", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return;
        }
        try
        {
            byte[] data = File.ReadAllBytes(txtFile.Text);
            byte[] decrypted = crypto.Decrypt(data);
            File.WriteAllBytes(txtFile.Text, decrypted); 
            lblStatus.Text = $"Файл расшифрован и перезаписан: {Path.GetFileName(txtFile.Text)}";
        }
        catch (Exception ex)
        {
            MessageBox.Show("Ошибка при расшифровке: " + ex.Message, "Ошибка", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }
}

public class KeyGenForm : Form
{
    public KeyGenForm(string text)
    {
        this.Text = "Процесс генерации ключей — подробности";
        this.Size = new Size(900, 700);
        TextBox tb = new TextBox()
        {
            Multiline = true,
            ReadOnly = true,
            ScrollBars = ScrollBars.Both,
            Font = new Font("Consolas", 10),
            Dock = DockStyle.Fill,
            Text = text
        };
        this.Controls.Add(tb);
    }
}

public class McElieceCrypto
{
    public int n = 7;
    public int k = 4;
    public int t = 1;

    public int N => n;
    public int K => k;
    public int T => t;

    // Матрицы
    public BitArray[] G;     
    public BitArray[] S;     
    public BitArray[] Sinv;  
    public BitArray[] P;     
    public BitArray[] Pinv;  
    public BitArray[] Gprime; 

    private Random rng = new Random();

    public McElieceCrypto()
    {
        
        G = new BitArray[k];
        for (int i = 0; i < k; i++) G[i] = new BitArray(n);
        for (int i = 0; i < k; i++) G[i][i] = true;
        G[0][4] = true; G[0][5] = true; G[0][6] = false;
        G[1][4] = true; G[1][5] = false; G[1][6] = true;
        G[2][4] = false; G[2][5] = true; G[2][6] = true;
        G[3][4] = true; G[3][5] = true; G[3][6] = true;
    }

    public void GenerateKeys()
    {
        S = GenerateRandomInvertibleMatrix(k);
        Sinv = InvertMatrix(S, k);

        P = GeneratePermutationMatrix(n);
        Pinv = InvertPermutation(P, n);

        var temp = MultiplyMatrices(S, G, k, k, n);    
        Gprime = MultiplyMatrices(temp, P, k, n, n);  
    }

    // ----------------- Шифрование -----------------
    public byte[] Encrypt(byte[] data)
    {
        if (Gprime == null) throw new Exception("Открытый ключ не сгенерирован.");

        int origLen = data.Length;
        int dataBits = origLen * 8;
        int paddedDataBits = ((dataBits + k - 1) / k) * k;
        int numBlocks = paddedDataBits / k;

       
        List<bool> dataBitsList = BytesToBitsLSB(data);
        
        while (dataBitsList.Count < paddedDataBits) dataBitsList.Add(false);

        List<bool> cipherBits = new List<bool>(numBlocks * n);

        for (int b = 0; b < numBlocks; b++)
        {
            BitArray m = new BitArray(k);
            for (int i = 0; i < k; i++) m[i] = dataBitsList[b * k + i];

            // c = m * G'
            BitArray c = MultiplyVectorMatrix(m, Gprime, k, n);

            int errors = rng.Next(t + 1); 
            if (errors > 0)
            {
                List<int> pos = Enumerable.Range(0, n).OrderBy(x => rng.Next()).Take(errors).ToList();
                foreach (int p in pos) c[p] = !c[p];
            }

        
            for (int i = 0; i < n; i++) cipherBits.Add(c[i]);
        }

        byte[] header = BitConverter.GetBytes(origLen);
        byte[] body = BitsToBytesLSB(cipherBits);
        byte[] outBytes = new byte[4 + body.Length];
        Array.Copy(header, 0, outBytes, 0, 4);
        Array.Copy(body, 0, outBytes, 4, body.Length);
        return outBytes;
    }

    // ----------------- Дешифрование -----------------
    public byte[] Decrypt(byte[] enc)
    {
        if (S == null || Sinv == null || P == null || Pinv == null || G == null) throw new Exception("Секретный ключ не сгенерирован.");

        if (enc.Length < 4) throw new Exception("Шифротекст слишком короткий (нет заголовка с длиной).");

        int origLen = BitConverter.ToInt32(enc, 0);
        if (origLen < 0) throw new Exception("Неверная длина исходного файла в заголовке.");

        int dataBits = origLen * 8;
        int paddedDataBits = ((dataBits + k - 1) / k) * k;
        int numBlocks = paddedDataBits / k;
        int cipherBitsNeeded = numBlocks * n;

        byte[] body = new byte[Math.Max(0, enc.Length - 4)];
        Array.Copy(enc, 4, body, 0, body.Length);

        List<bool> allBits = BytesToBitsLSB(body);
        if (allBits.Count < cipherBitsNeeded)
            throw new Exception("Неверная длина шифротекста: не хватает бит для декодирования.");
      
        List<bool> cipherBits = allBits.GetRange(0, cipherBitsNeeded);

        List<bool> outDataBits = new List<bool>(paddedDataBits);

        BitArray[] H = GetParityCheckMatrix();

        for (int b = 0; b < numBlocks; b++)
        {
            BitArray c = new BitArray(n);
            for (int i = 0; i < n; i++) c[i] = cipherBits[b * n + i];

            BitArray c1 = MultiplyVectorMatrix(c, Pinv, n, n);

            BitArray s = new BitArray(H.Length);
            for (int i = 0; i < H.Length; i++)
            {
                bool sum = false;
                for (int j = 0; j < n; j++) sum ^= (H[i][j] && c1[j]);
                s[i] = sum;
            }

            int errorPos = -1;
            for (int col = 0; col < n; col++)
            {
                bool match = true;
                for (int r = 0; r < H.Length; r++)
                {
                    if (H[r][col] != s[r]) { match = false; break; }
                }
                if (match) { errorPos = col; break; }
            }

            if (errorPos != -1)
            {
                c1[errorPos] = !c1[errorPos];
            }

            BitArray m1 = new BitArray(k);
            for (int i = 0; i < k; i++) m1[i] = c1[i];

            BitArray m = MultiplyVectorMatrix(m1, Sinv, k, k);

            for (int i = 0; i < k; i++) outDataBits.Add(m[i]);
        }

        List<bool> usefulBits = outDataBits.GetRange(0, dataBits);
        byte[] result = BitsToBytesLSB(usefulBits);

        if (result.Length > origLen) Array.Resize(ref result, origLen);
        return result;
    }



    private BitArray[] GenerateRandomInvertibleMatrix(int size)
    {
        BitArray[] mat;
        do
        {
            mat = new BitArray[size];
            for (int i = 0; i < size; i++)
            {
                mat[i] = new BitArray(size);
                for (int j = 0; j < size; j++) mat[i][j] = rng.Next(2) == 1;
            }
        } while (GaussianElimination(CopyMatrix(mat, size, size), size, size) != size);
        return mat;
    }

    private BitArray[] GeneratePermutationMatrix(int size)
    {
        int[] perm = Enumerable.Range(0, size).OrderBy(x => rng.Next()).ToArray();
        BitArray[] mat = new BitArray[size];
        for (int i = 0; i < size; i++)
        {
            mat[i] = new BitArray(size);
            mat[i][perm[i]] = true;
        }
        return mat;
    }

    private BitArray[] InvertPermutation(BitArray[] perm, int size)
    {
        BitArray[] inv = new BitArray[size];
        for (int i = 0; i < size; i++) inv[i] = new BitArray(size);
        for (int i = 0; i < size; i++)
            for (int j = 0; j < size; j++)
                if (perm[i][j]) inv[j][i] = true;
        return inv;
    }

    private BitArray[] MultiplyMatrices(BitArray[] a, BitArray[] b, int rowa, int cola, int colb)
    {
        BitArray[] res = new BitArray[rowa];
        for (int i = 0; i < rowa; i++)
        {
            res[i] = new BitArray(colb);
            for (int j = 0; j < colb; j++)
            {
                bool sum = false;
                for (int p = 0; p < cola; p++) sum ^= (a[i][p] && b[p][j]);
                res[i][j] = sum;
            }
        }
        return res;
    }

    private BitArray MultiplyVectorMatrix(BitArray v, BitArray[] mat, int kv, int nv)
    {
        BitArray res = new BitArray(nv);
        for (int j = 0; j < nv; j++)
        {
            bool sum = false;
            for (int p = 0; p < kv; p++) sum ^= (v[p] && mat[p][j]);
            res[j] = sum;
        }
        return res;
    }

    private int GaussianElimination(BitArray[] mat, int rows, int cols)
    {
        int rank = 0;
        for (int col = 0; col < cols && rank < rows; col++)
        {
            int pivot = -1;
            for (int row = rank; row < rows; row++)
            {
                if (mat[row][col]) { pivot = row; break; }
            }
            if (pivot == -1) continue;
            if (pivot != rank)
            {
                var tmp = mat[rank];
                mat[rank] = mat[pivot];
                mat[pivot] = tmp;
            }
            // убираем 1 в этом столбце у всех остальных строк
            for (int row = 0; row < rows; row++)
            {
                if (row != rank && mat[row][col])
                {
                    mat[row] = XorBitArrays(mat[row], mat[rank], cols);
                }
            }
            rank++;
        }
        return rank;
    }

    private BitArray[] InvertMatrix(BitArray[] mat, int size)
    {
        BitArray[] aug = new BitArray[size];
        for (int i = 0; i < size; i++)
        {
            aug[i] = new BitArray(2 * size);
            for (int j = 0; j < size; j++) aug[i][j] = mat[i][j];
            aug[i][size + i] = true;
        }
        GaussianElimination(aug, size, 2 * size);

        BitArray[] inv = new BitArray[size];
        for (int i = 0; i < size; i++)
        {
            inv[i] = new BitArray(size);
            for (int j = 0; j < size; j++) inv[i][j] = aug[i][size + j];
        }
        return inv;
    }

    private BitArray XorBitArrays(BitArray a, BitArray b, int len)
    {
        BitArray res = new BitArray(len);
        for (int i = 0; i < len; i++) res[i] = a[i] ^ b[i];
        return res;
    }

    private BitArray[] CopyMatrix(BitArray[] mat, int rows, int cols)
    {
        BitArray[] copy = new BitArray[rows];
        for (int i = 0; i < rows; i++)
        {
            copy[i] = new BitArray(cols);
            for (int j = 0; j < cols; j++) copy[i][j] = mat[i][j];
        }
        return copy;
    }

    
    public string MatrixToString(BitArray[] mat)
    {
        if (mat == null) return "(null)";
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < mat.Length; i++)
        {
            for (int j = 0; j < mat[i].Length; j++) sb.Append(mat[i][j] ? '1' : '0');
            sb.AppendLine();
        }
        return sb.ToString();
    }

    public string PermutationToString(BitArray[] perm)
    {
        if (perm == null) return "(null)";
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < perm.Length; i++)
        {
            int col = -1;
            for (int j = 0; j < perm[i].Length; j++) if (perm[i][j]) { col = j; break; }
            sb.AppendFormat("{0} -> {1}", i, col);
            if (i < perm.Length - 1) sb.Append(", ");
            if ((i + 1) % 8 == 0) sb.AppendLine();
        }
        sb.AppendLine();
        return sb.ToString();
    }

    private List<bool> BytesToBitsLSB(byte[] data)
    {
        List<bool> bits = new List<bool>(data.Length * 8);
        foreach (byte b in data)
            for (int i = 0; i < 8; i++) bits.Add(((b >> i) & 1) == 1);
        return bits;
    }

    private byte[] BitsToBytesLSB(List<bool> bits)
    {
        int len = (bits.Count + 7) / 8;
        byte[] res = new byte[len];
        for (int i = 0; i < bits.Count; i++) if (bits[i]) res[i / 8] |= (byte)(1 << (i % 8));
        return res;
    }

    // -----------------  matrix -----------------
    private BitArray[] GetParityCheckMatrix()
    {
        BitArray[] H = new BitArray[3];
        for (int i = 0; i < 3; i++) H[i] = new BitArray(7);
     
        H[0][0] = true; H[0][1] = true; H[0][2] = false; H[0][3] = true; H[0][4] = true; H[0][5] = false; H[0][6] = false;
    
        H[1][0] = true; H[1][1] = false; H[1][2] = true; H[1][3] = true; H[1][4] = false; H[1][5] = true; H[1][6] = false;
      
        H[2][0] = false; H[2][1] = true; H[2][2] = true; H[2][3] = true; H[2][4] = false; H[2][5] = false; H[2][6] = true;
        return H;
    }
}
