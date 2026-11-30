using System;
using System.Drawing;
using System.IO;
using System.Text;
using System.Windows.Forms;

namespace MadoraInstaller
{
    public class MainForm : Form
    {
        private TextBox txtBoot;
        private TextBox txtRoms;
        private RichTextBox txtLog;
        private Button btnInstall;
        private Button btnRestore;

        public MainForm()
        {
            Text = "MADORA INSTALLER";
            Size = new Size(600, 500);
            StartPosition = FormStartPosition.CenterScreen;
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = false;
            BackColor = Color.FromArgb(245, 249, 255);
            Font = new Font("Segoe UI", 9.5f);

            // ─── Title ─────────────────────────────────────────────
            Controls.Add(new Label
            {
                Text = "MADORA INSTALLER",
                Font = new Font("Segoe UI", 17f, FontStyle.Bold),
                ForeColor = Color.FromArgb(28, 36, 48),
                Location = new Point(22, 14),
                AutoSize = true
            });
            Controls.Add(new Label
            {
                Text = "dArkOS (RK3326 · RG351MP) · Plug & Play · 60 FPS",
                ForeColor = Color.FromArgb(100, 115, 130),
                Location = new Point(24, 48),
                AutoSize = true
            });

            // ─── Separator ─────────────────────────────────────────
            var sep = new Panel { Location = new Point(24, 70), Size = new Size(540, 1), BackColor = Color.FromArgb(210, 220, 235) };
            Controls.Add(sep);

            // ─── Path rows ─────────────────────────────────────────
            int y = 82;
            txtBoot = AddPathRow("Partición BOOT (D:\\):",
                                 Directory.Exists(@"D:\") && File.Exists(@"D:\boot.ini") ? @"D:\" : "", y);
            y += 42;
            txtRoms = AddPathRow("Partición EASYROMS:",
                                 Directory.Exists(@"E:\") ? @"E:\" : "", y);
            y += 50;

            // ─── Info box ──────────────────────────────────────────
            var info = new Label
            {
                Text = "El instalador copiará en BOOT: boot.ini (LF), Image, todos los .dtb originales y logo.bmp de Madora.\n"
                     + "En EASYROMS: madora-ui (ARM64), assets, sonidos y scripts de activación.",
                ForeColor = Color.FromArgb(60, 80, 110),
                Location = new Point(24, y),
                Size = new Size(540, 48),
                Font = new Font("Segoe UI", 8.8f)
            };
            Controls.Add(info);
            y += 56;

            // ─── Buttons ───────────────────────────────────────────
            btnInstall = new Button
            {
                Text = "▶  INSTALAR EN TARJETA SD",
                BackColor = Color.FromArgb(85, 168, 240),
                ForeColor = Color.White,
                FlatStyle = FlatStyle.Flat,
                Font = new Font("Segoe UI", 10.5f, FontStyle.Bold),
                Location = new Point(24, y),
                Size = new Size(360, 42),
                Cursor = Cursors.Hand
            };
            btnInstall.FlatAppearance.BorderSize = 0;
            btnInstall.Click += OnInstallClick;
            Controls.Add(btnInstall);

            btnRestore = new Button
            {
                Text = "↩  RESTAURAR BOOT (.bak)",
                BackColor = Color.FromArgb(224, 232, 245),
                ForeColor = Color.FromArgb(35, 50, 70),
                FlatStyle = FlatStyle.Flat,
                Font = new Font("Segoe UI", 9.5f, FontStyle.Bold),
                Location = new Point(394, y),
                Size = new Size(170, 42),
                Cursor = Cursors.Hand
            };
            btnRestore.FlatAppearance.BorderSize = 0;
            btnRestore.Click += OnRestoreClick;
            Controls.Add(btnRestore);
            y += 54;

            // ─── Log ───────────────────────────────────────────────
            txtLog = new RichTextBox
            {
                Location = new Point(24, y),
                Size = new Size(540, 185),
                ReadOnly = true,
                BackColor = Color.White,
                BorderStyle = BorderStyle.FixedSingle,
                Font = new Font("Consolas", 8.5f)
            };
            Controls.Add(txtLog);

            Log("Listo. Selecciona las unidades de tu tarjeta SD y pulsa INSTALAR.");
        }

        // ── Helpers ──────────────────────────────────────────────────

        private TextBox AddPathRow(string label, string defVal, int y)
        {
            Controls.Add(new Label { Text = label, Location = new Point(24, y + 5), Size = new Size(175, 22) });
            var txt = new TextBox { Text = defVal, Location = new Point(204, y), Size = new Size(282, 24) };
            var btn = new Button { Text = "...", Location = new Point(492, y - 1), Size = new Size(72, 26) };
            btn.Click += delegate
            {
                using (var dlg = new FolderBrowserDialog())
                    if (dlg.ShowDialog() == DialogResult.OK) txt.Text = dlg.SelectedPath;
            };
            Controls.Add(txt);
            Controls.Add(btn);
            return txt;
        }

        private void Log(string msg)
        {
            txtLog.AppendText(msg + "\n");
            txtLog.ScrollToCaret();
        }

        private static void WriteUnixLf(string srcPath, string dstPath)
        {
            var text = File.ReadAllText(srcPath).Replace("\r\n", "\n").Replace("\r", "\n");
            File.WriteAllText(dstPath, text, new UTF8Encoding(false));
        }

        private static void CopyDir(string src, string dst)
        {
            Directory.CreateDirectory(dst);
            foreach (var f in Directory.GetFiles(src))
                File.Copy(f, Path.Combine(dst, Path.GetFileName(f)), true);
            foreach (var d in Directory.GetDirectories(src))
                CopyDir(d, Path.Combine(dst, Path.GetFileName(d)));
        }

        // ── Restore ───────────────────────────────────────────────────

        private void OnRestoreClick(object sender, EventArgs e)
        {
            string boot = txtBoot.Text.Trim();
            if (!Directory.Exists(boot)) { Log("[ERROR] Partición BOOT no encontrada."); return; }

            int restored = 0;
            // Restore boot.ini
            string bakIni = Path.Combine(boot, "boot.ini.bak");
            if (File.Exists(bakIni))
            {
                WriteUnixLf(bakIni, Path.Combine(boot, "boot.ini"));
                Log("[OK] boot.ini restaurado (LF).");
                restored++;
            }
            // Restore logo
            string bakLogo = Path.Combine(boot, "logo.bmp.bak");
            if (File.Exists(bakLogo))
            {
                File.Copy(bakLogo, Path.Combine(boot, "logo.bmp"), true);
                Log("[OK] logo.bmp restaurado.");
                restored++;
            }
            // Restore DTBs
            foreach (var f in Directory.GetFiles(boot, "*.dtb.bak"))
            {
                string dst = f.Substring(0, f.Length - 4); // strip .bak
                File.Copy(f, dst, true);
                Log("[OK] DTB restaurado: " + Path.GetFileName(dst));
                restored++;
            }
            if (restored == 0) Log("[AVISO] No se encontraron archivos .bak para restaurar.");
        }

        // ── Install ───────────────────────────────────────────────────

        private void OnInstallClick(object sender, EventArgs e)
        {
            string appDir = AppDomain.CurrentDomain.BaseDirectory;
            string bootSrc = Path.Combine(appDir, "boot");
            Log("--- Iniciando instalación ---");

            try
            {
                // ── STEP 1 · BOOT partition ──────────────────────────────
                string boot = txtBoot.Text.Trim();
                if (Directory.Exists(boot))
                {
                    // boot.ini — backup then write with Unix LF
                    string srcIni = Path.Combine(bootSrc, "boot.ini");
                    string dstIni = Path.Combine(boot, "boot.ini");
                    if (File.Exists(dstIni) && !File.Exists(dstIni + ".bak"))
                        File.Copy(dstIni, dstIni + ".bak", false);
                    if (File.Exists(srcIni))
                    {
                        WriteUnixLf(srcIni, dstIni);
                        Log("[OK] boot.ini copiado (Unix LF, U-Boot safe).");
                    }

                    // logo.bmp — backup then copy Madora version
                    string dstLogo = Path.Combine(boot, "logo.bmp");
                    if (File.Exists(dstLogo) && !File.Exists(dstLogo + ".bak"))
                        File.Copy(dstLogo, dstLogo + ".bak", false);
                    string srcLogo = Path.Combine(bootSrc, "logo.bmp");
                    if (File.Exists(srcLogo))
                    {
                        File.Copy(srcLogo, dstLogo, true);
                        Log("[OK] logo.bmp de Madora copiado.");
                    }

                    // Image (kernel) — only copy if NOT already identical size
                    string srcImg = Path.Combine(bootSrc, "Image");
                    string dstImg = Path.Combine(boot, "Image");
                    if (File.Exists(srcImg))
                    {
                        long srcSz = new FileInfo(srcImg).Length;
                        long dstSz = File.Exists(dstImg) ? new FileInfo(dstImg).Length : -1;
                        if (srcSz != dstSz)
                        {
                            File.Copy(srcImg, dstImg, true);
                            Log("[OK] Image (kernel) copiado.");
                        }
                        else
                        {
                            Log("[OK] Image ya es la misma; sin cambios.");
                        }
                    }

                    // All .dtb files — backup originals then copy ours
                    foreach (var f in Directory.GetFiles(bootSrc, "*.dtb"))
                    {
                        string name = Path.GetFileName(f);
                        string dst  = Path.Combine(boot, name);
                        if (File.Exists(dst) && !File.Exists(dst + ".bak"))
                            File.Copy(dst, dst + ".bak", false);
                        File.Copy(f, dst, true);
                        Log("[OK] DTB copiado: " + name);
                    }

                    // Also copy any .bak DTBs we have (they're the user's originals)
                    foreach (var f in Directory.GetFiles(bootSrc, "*.dtb.bak"))
                    {
                        string dst = Path.Combine(boot, Path.GetFileName(f));
                        if (!File.Exists(dst))
                        {
                            File.Copy(f, dst, false);
                            Log("[INFO] DTB .bak preservado: " + Path.GetFileName(f));
                        }
                    }
                }
                else
                {
                    Log("[AVISO] Partición BOOT no encontrada; omitiendo paso BOOT.");
                }

                // ── STEP 2 · EASYROMS partition ──────────────────────────
                string roms = txtRoms.Text.Trim();
                if (!Directory.Exists(roms))
                {
                    Log("[AVISO] EASYROMS no encontrada; instalación de UI omitida.");
                    Log("--- Finalizado (solo BOOT) ---");
                    return;
                }

                string dstMadora = Path.Combine(roms, "madora");
                Directory.CreateDirectory(dstMadora);
                Directory.CreateDirectory(Path.Combine(dstMadora, "widgets"));
                Directory.CreateDirectory(Path.Combine(roms, "ports"));

                // Assets
                string srcAssets = Path.Combine(appDir, "assets");
                if (Directory.Exists(srcAssets))
                {
                    CopyDir(srcAssets, Path.Combine(dstMadora, "assets"));
                    Log("[OK] Assets copiados (iconos, música, sonidos).");
                }

                // Binary
                string[] binCandidates = {
                    Path.Combine(appDir, "madora-ui"),
                    Path.Combine(appDir, "dist", "madora", "madora-ui")
                };
                bool binFound = false;
                foreach (var bin in binCandidates)
                {
                    if (File.Exists(bin))
                    {
                        File.Copy(bin, Path.Combine(dstMadora, "madora-ui"), true);
                        Log("[OK] Binario ARM64 madora-ui copiado.");
                        binFound = true;
                        break;
                    }
                }
                if (!binFound)
                    Log("[PENDIENTE] Falta 'madora-ui' ARM64 junto al .exe — descárgalo de GitHub Actions.");

                // Scripts
                string toolsDir = Path.Combine(roms, "tools");
                Directory.CreateDirectory(toolsDir);
                string srcScripts = Path.Combine(appDir, "installer", "scripts");
                if (Directory.Exists(srcScripts))
                {
                    foreach (var s in Directory.GetFiles(srcScripts, "*.sh"))
                        WriteUnixLf(s, Path.Combine(toolsDir, Path.GetFileName(s)));
                    Log("[OK] Scripts creados en EASYROMS\\tools (Unix LF).");
                }

                Log("--- Instalación completa ---");
                MessageBox.Show(
                    "¡Instalación completada!\n\nSaca la SD, ponla en tu consola y ejecuta:\nOptions → Tools → Activar Madora UI",
                    "MADORA INSTALLER",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Information);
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
