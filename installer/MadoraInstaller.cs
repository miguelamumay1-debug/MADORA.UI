using System;
using System.Drawing;
using System.IO;
using System.Windows.Forms;

namespace MadoraInstaller
{
    public class MainForm : Form
    {
        private TextBox txtBoot;
        private TextBox txtRoms;
        private TextBox txtDtb;
        private CheckBox chkBootSplash;
        private CheckBox chkUiAssets;
        private CheckBox chkScripts;
        private RichTextBox txtLog;
        private Button btnInstall;

        public MainForm()
        {
            Text = "MADORA INSTALLER";
            Size = new Size(580, 520);
            StartPosition = FormStartPosition.CenterScreen;
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = false;
            BackColor = Color.FromArgb(245, 249, 255);
            Font = new Font("Segoe UI", 9.5f);

            var lblTitle = new Label
            {
                Text = "Madora OS - Plug & Play Installer",
                Font = new Font("Segoe UI", 16f, FontStyle.Bold),
                ForeColor = Color.FromArgb(28, 36, 48),
                Location = new Point(22, 16),
                AutoSize = true
            };
            Controls.Add(lblTitle);

            var lblSub = new Label
            {
                Text = "dArkOS / ArkOS (RK3326) + DTB + Madora UI (60 FPS)",
                ForeColor = Color.FromArgb(95, 110, 128),
                Location = new Point(24, 48),
                AutoSize = true
            };
            Controls.Add(lblSub);

            int y = 85;
            txtBoot = AddPathRow("Particion BOOT (ej. D:\\):", Directory.Exists(@"D:\") && File.Exists(@"D:\boot.ini") ? @"D:\" : "", y);
            y += 42;
            txtRoms = AddPathRow("Particion EASYROMS / roms:", Directory.Exists(@"E:\") ? @"E:\" : "", y);
            y += 42;
            txtDtb = AddFileRow("Archivo DTB especifico:", File.Exists(@"D:\rk3326-rg351mp-linux.dtb") ? @"D:\rk3326-rg351mp-linux.dtb" : "", y);
            y += 48;

            chkBootSplash = new CheckBox
            {
                Text = "Instalar Boot limpio (boot.ini silencioso + logo.bmp Madora + DTB)",
                Checked = true,
                Location = new Point(24, y),
                AutoSize = true
            };
            Controls.Add(chkBootSplash);
            y += 28;

            chkUiAssets = new CheckBox
            {
                Text = "Copiar Madora UI, iconos, musica, sonidos y carpeta de widgets a EASYROMS\\madora",
                Checked = true,
                Location = new Point(24, y),
                AutoSize = true
            };
            Controls.Add(chkUiAssets);
            y += 28;

            chkScripts = new CheckBox
            {
                Text = "Crear scripts en EASYROMS\\tools (Activar Madora UI / Restaurar ES)",
                Checked = true,
                Location = new Point(24, y),
                AutoSize = true
            };
            Controls.Add(chkScripts);
            y += 38;

            btnInstall = new Button
            {
                Text = "INSTALAR EN TARJETA SD",
                BackColor = Color.FromArgb(95, 175, 245),
                ForeColor = Color.White,
                FlatStyle = FlatStyle.Flat,
                Font = new Font("Segoe UI", 10.5f, FontStyle.Bold),
                Location = new Point(24, y),
                Size = new Size(516, 40),
                Cursor = Cursors.Hand
            };
            btnInstall.FlatAppearance.BorderSize = 0;
            btnInstall.Click += OnInstallClick;
            Controls.Add(btnInstall);
            y += 52;

            txtLog = new RichTextBox
            {
                Location = new Point(24, y),
                Size = new Size(516, 135),
                ReadOnly = true,
                BackColor = Color.White,
                BorderStyle = BorderStyle.FixedSingle,
                Font = new Font("Consolas", 8.5f)
            };
            Controls.Add(txtLog);

            Log("Listo. Selecciona tus unidades BOOT / EASYROMS y pulsa INSTALAR.");
        }

        private TextBox AddPathRow(string label, string defVal, int y)
        {
            var lbl = new Label { Text = label, Location = new Point(24, y + 4), Size = new Size(180, 22) };
            var txt = new TextBox { Text = defVal, Location = new Point(208, y), Size = new Size(250, 24) };
            var btn = new Button { Text = "...", Location = new Point(466, y - 1), Size = new Size(74, 26) };
            btn.Click += delegate
            {
                using (var dlg = new FolderBrowserDialog())
                {
                    if (dlg.ShowDialog() == DialogResult.OK) txt.Text = dlg.SelectedPath;
                }
            };
            Controls.Add(lbl); Controls.Add(txt); Controls.Add(btn);
            return txt;
        }

        private TextBox AddFileRow(string label, string defVal, int y)
        {
            var lbl = new Label { Text = label, Location = new Point(24, y + 4), Size = new Size(180, 22) };
            var txt = new TextBox { Text = defVal, Location = new Point(208, y), Size = new Size(250, 24) };
            var btn = new Button { Text = "...", Location = new Point(466, y - 1), Size = new Size(74, 26) };
            btn.Click += delegate
            {
                using (var dlg = new OpenFileDialog())
                {
                    dlg.Filter = "DTB files (*.dtb)|*.dtb|All files (*.*)|*.*";
                    if (dlg.ShowDialog() == DialogResult.OK) txt.Text = dlg.FileName;
                }
            };
            Controls.Add(lbl); Controls.Add(txt); Controls.Add(btn);
            return txt;
        }

        private void Log(string msg)
        {
            txtLog.AppendText(msg + Environment.NewLine);
            txtLog.ScrollToCaret();
        }

        private static void CopyDirectory(string src, string dst)
        {
            Directory.CreateDirectory(dst);
            foreach (string file in Directory.GetFiles(src))
            {
                File.Copy(file, Path.Combine(dst, Path.GetFileName(file)), true);
            }
            foreach (string dir in Directory.GetDirectories(src))
            {
                CopyDirectory(dir, Path.Combine(dst, Path.GetFileName(dir)));
            }
        }

        private void OnInstallClick(object sender, EventArgs e)
        {
            string appDir = AppDomain.CurrentDomain.BaseDirectory;
            Log("--- Iniciando instalacion ---");

            try
            {
                if (chkBootSplash.Checked)
                {
                    string bootDir = txtBoot.Text.Trim();
                    if (string.IsNullOrEmpty(bootDir) || !Directory.Exists(bootDir))
                    {
                        Log("[ERROR] Ruta BOOT no valida.");
                        return;
                    }

                    string srcBootIni = Path.Combine(appDir, "boot", "boot.ini");
                    string srcLogo = Path.Combine(appDir, "boot", "logo.bmp");
                    string dstBootIni = Path.Combine(bootDir, "boot.ini");
                    string dstLogo = Path.Combine(bootDir, "logo.bmp");

                    if (File.Exists(dstBootIni) && !File.Exists(dstBootIni + ".bak"))
                        File.Copy(dstBootIni, dstBootIni + ".bak", false);
                    if (File.Exists(dstLogo) && !File.Exists(dstLogo + ".bak"))
                        File.Copy(dstLogo, dstLogo + ".bak", false);

                    if (File.Exists(srcBootIni)) { File.Copy(srcBootIni, dstBootIni, true); Log("[OK] boot.ini silencioso copiado."); }
                    if (File.Exists(srcLogo)) { File.Copy(srcLogo, dstLogo, true); Log("[OK] logo.bmp de Madora copiado."); }

                    string dtbPath = txtDtb.Text.Trim();
                    if (!string.IsNullOrEmpty(dtbPath) && File.Exists(dtbPath))
                    {
                        string dstDtb = Path.Combine(bootDir, Path.GetFileName(dtbPath));
                        if (!string.Equals(Path.GetFullPath(dtbPath), Path.GetFullPath(dstDtb), StringComparison.OrdinalIgnoreCase))
                        {
                            File.Copy(dtbPath, dstDtb, true);
                        }
                        Log("[OK] DTB verificado en BOOT: " + Path.GetFileName(dtbPath));
                    }
                }

                string romsDir = txtRoms.Text.Trim();
                if ((chkUiAssets.Checked || chkScripts.Checked) && (string.IsNullOrEmpty(romsDir) || !Directory.Exists(romsDir)))
                {
                    Log("[AVISO] Ruta EASYROMS no seleccionada o no existe; omitiendo copia de UI/scripts.");
                    return;
                }

                if (chkUiAssets.Checked)
                {
                    string dstMadora = Path.Combine(romsDir, "madora");
                    Directory.CreateDirectory(dstMadora);
                    Directory.CreateDirectory(Path.Combine(dstMadora, "widgets"));
                    Directory.CreateDirectory(Path.Combine(romsDir, "ports"));

                    string srcAssets = Path.Combine(appDir, "assets");
                    if (Directory.Exists(srcAssets))
                    {
                        CopyDirectory(srcAssets, Path.Combine(dstMadora, "assets"));
                        Log("[OK] Assets (iconos, musica, sonidos) copiados a " + dstMadora);
                    }

                    string bin1 = Path.Combine(appDir, "madora-ui");
                    string bin2 = Path.Combine(appDir, "dist", "madora", "madora-ui");
                    if (File.Exists(bin1))
                    {
                        File.Copy(bin1, Path.Combine(dstMadora, "madora-ui"), true);
                        Log("[OK] Binario ARM64 madora-ui copiado.");
                    }
                    else if (File.Exists(bin2))
                    {
                        File.Copy(bin2, Path.Combine(dstMadora, "madora-ui"), true);
                        Log("[OK] Binario ARM64 madora-ui copiado desde dist.");
                    }
                    else
                    {
                        Log("[PENDIENTE] Falta el binario compilado 'madora-ui' (ARM64).");
                        Log("            Compilalo con GitHub Actions (.github/workflows/build-arm64.yml) y ponlo junto a este .exe.");
                    }
                }

                if (chkScripts.Checked)
                {
                    string toolsDir = Path.Combine(romsDir, "tools");
                    Directory.CreateDirectory(toolsDir);
                    string srcScripts = Path.Combine(appDir, "installer", "scripts");
                    if (Directory.Exists(srcScripts))
                    {
                        foreach (string s in Directory.GetFiles(srcScripts, "*.sh"))
                        {
                            string content = File.ReadAllText(s).Replace("\r\n", "\n");
                            File.WriteAllText(Path.Combine(toolsDir, Path.GetFileName(s)), content);
                        }
                        Log("[OK] Scripts creados en " + toolsDir + " (formato LF Linux).");
                    }
                }

                Log("--- Proceso finalizado! ---");
                MessageBox.Show("Instalacion completada. Revisa el registro para ver detalles.", "MADORA INSTALLER", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception ex)
            {
                Log("[ERROR] " + ex.Message);
            }
        }

        [STAThread]
        public static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm());
        }
    }
}
