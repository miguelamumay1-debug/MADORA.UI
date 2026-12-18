using System;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;

namespace MadoraInstaller
{
    public class MainForm : Form
    {
        private int currentStep = 0;
        private Panel[] pages = new Panel[4];
        private Label[] stepPills = new Label[4];

        // Step 1
        private TextBox txtBoot;
        private TextBox txtRoms;
        private Label lblDetectStatus;

        // Step 2
        private RadioButton rbModeMadora;
        private RadioButton rbModeRestoreEs;
        private CheckBox chkBootFiles;
        private CheckBox chkPrepEasyRoms;
        private ComboBox cmbConsoleProfile;
        private TextBox txtCustomBootPackage;
        private Button btnBrowseBootPackage;

        // Step 3
        private ProgressBar progBar;
        private RichTextBox txtLog;

        // Step 4
        private Label lblDoneSummary;

        private Button btnBack;
        private Button btnNext;

        public MainForm()
        {
            Text = "MADORA INSTALLER";
            Size = new Size(640, 500);
            StartPosition = FormStartPosition.CenterScreen;
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = false;
            BackColor = Color.FromArgb(244, 248, 254);
            Font = new Font("Segoe UI", 9.5f);

            // Header
            var header = new Panel { Location = new Point(0, 0), Size = new Size(640, 100), BackColor = Color.White };
            Controls.Add(header);

            string wmPath = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "assets", "icons", "madora_wordmark.png");
            if (File.Exists(wmPath))
            {
                var pic = new PictureBox
                {
                    Image = Image.FromFile(wmPath),
                    SizeMode = PictureBoxSizeMode.Zoom,
                    Location = new Point(26, 16),
                    Size = new Size(138, 22)
                };
                header.Controls.Add(pic);
                header.Controls.Add(new Label
                {
                    Text = "installer",
                    Font = new Font("Segoe UI", 12f, FontStyle.Regular),
                    ForeColor = Color.FromArgb(100, 116, 134),
                    Location = new Point(170, 14),
                    AutoSize = true
                });
            }
            else
            {
                header.Controls.Add(new Label
                {
                    Text = "madora installer",
                    Font = new Font("Segoe UI", 17f, FontStyle.Bold),
                    ForeColor = Color.FromArgb(24, 30, 40),
                    Location = new Point(26, 14),
                    AutoSize = true
                });
            }

            string[] titles = { "1. Unidades", "2. Opciones", "3. Instalando", "4. Listo" };
            int px = 26;
            for (int i = 0; i < 4; i++)
            {
                stepPills[i] = new Label
                {
                    Text = titles[i],
                    Location = new Point(px, 56),
                    Size = new Size(134, 26),
                    TextAlign = ContentAlignment.MiddleCenter,
                    Font = new Font("Segoe UI", 9f, FontStyle.Bold),
                    BackColor = Color.FromArgb(236, 242, 250),
                    ForeColor = Color.FromArgb(100, 115, 134)
                };
                header.Controls.Add(stepPills[i]);
                px += 144;
            }

            // Pages container
            for (int i = 0; i < 4; i++)
            {
                pages[i] = new Panel
                {
                    Location = new Point(24, 110),
                    Size = new Size(576, 285),
                    BackColor = Color.White,
                    Visible = false
                };
                Controls.Add(pages[i]);
            }

            BuildStep1();
            BuildStep2();
            BuildStep3();
            BuildStep4();

            // Footer nav
            btnBack = new Button
            {
                Text = "< Atrás",
                Location = new Point(24, 412),
                Size = new Size(110, 38),
                FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(228, 235, 246),
                ForeColor = Color.FromArgb(40, 52, 68),
                Font = new Font("Segoe UI", 9.5f, FontStyle.Bold),
                Cursor = Cursors.Hand
            };
            btnBack.FlatAppearance.BorderSize = 0;
            btnBack.Click += delegate { if (currentStep == 1) ShowStep(0); };
            Controls.Add(btnBack);

            btnNext = new Button
            {
                Text = "Siguiente >",
                Location = new Point(430, 412),
                Size = new Size(170, 38),
                FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(88, 174, 248),
                ForeColor = Color.White,
                Font = new Font("Segoe UI", 10f, FontStyle.Bold),
                Cursor = Cursors.Hand
            };
            btnNext.FlatAppearance.BorderSize = 0;
            btnNext.Click += OnNextClick;
            Controls.Add(btnNext);

            AutoDetectDrives();
            ShowStep(0);
        }

        private void BuildStep1()
        {
            var p = pages[0];
            p.Controls.Add(new Label
            {
                Text = "Paso 1: Selecciona las particiones de tu tarjeta SD",
                Font = new Font("Segoe UI", 12f, FontStyle.Bold),
                ForeColor = Color.FromArgb(24, 30, 40),
                Location = new Point(20, 18),
                AutoSize = true
            });

            txtBoot = AddRow(p, "Partición BOOT:", 68);
            txtRoms = AddRow(p, "Partición EASYROMS:", 116);

            var btnScan = new Button
            {
                Text = "Detectar SD automáticamente",
                Location = new Point(20, 168),
                Size = new Size(210, 34),
                FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(232, 242, 254),
                ForeColor = Color.FromArgb(40, 105, 180),
                Font = new Font("Segoe UI", 9f, FontStyle.Bold),
                Cursor = Cursors.Hand
            };
            btnScan.FlatAppearance.BorderSize = 0;
            btnScan.Click += delegate { AutoDetectDrives(); };
            p.Controls.Add(btnScan);

            lblDetectStatus = new Label
            {
                Location = new Point(20, 214),
                Size = new Size(536, 54),
                ForeColor = Color.FromArgb(75, 90, 110)
            };
            p.Controls.Add(lblDetectStatus);
        }

        private void BuildStep2()
        {
            var p = pages[1];
            p.Controls.Add(new Label
            {
                Text = "Paso 2: ¿Qué deseas hacer en tu consola?",
                Font = new Font("Segoe UI", 12f, FontStyle.Bold),
                ForeColor = Color.FromArgb(24, 30, 40),
                Location = new Point(20, 18),
                AutoSize = true
            });

            rbModeMadora = new RadioButton
            {
                Text = "Instalar / Actualizar Madora UI (desactiva EmulationStation automáticamente)",
                Checked = true,
                Location = new Point(24, 62),
                Size = new Size(530, 26),
                Font = new Font("Segoe UI", 9.5f, FontStyle.Bold)
            };
            p.Controls.Add(rbModeMadora);

            rbModeRestoreEs = new RadioButton
            {
                Text = "Restaurar EmulationStation original y arranque clásico (.bak)",
                Location = new Point(24, 91),
                Size = new Size(530, 26),
                Font = new Font("Segoe UI", 9.5f)
            };
            p.Controls.Add(rbModeRestoreEs);

            p.Controls.Add(new Label
            {
                Text = "Modelo de consola:",
                Location = new Point(24, 122),
                Size = new Size(130, 24),
                TextAlign = ContentAlignment.MiddleLeft
            });
            cmbConsoleProfile = new ComboBox
            {
                DropDownStyle = ComboBoxStyle.DropDownList,
                Location = new Point(155, 120),
                Size = new Size(400, 26),
                Font = new Font("Segoe UI", 9f)
            };
            cmbConsoleProfile.Items.AddRange(new object[] {
                "Detectar automáticamente (recomendado)",
                "R36S / RG351MP compatible (perfil oficial RK3326)",
                "Paquete BOOT personalizado de otra consola"
            });
            cmbConsoleProfile.SelectedIndex = 0;
            cmbConsoleProfile.SelectedIndexChanged += delegate
            {
                bool custom = cmbConsoleProfile.SelectedIndex == 2;
                txtCustomBootPackage.Enabled = custom;
                btnBrowseBootPackage.Enabled = custom;
            };
            p.Controls.Add(cmbConsoleProfile);

            txtCustomBootPackage = new TextBox
            {
                Location = new Point(24, 153),
                Size = new Size(432, 24),
                ReadOnly = true,
                Enabled = false,
                PlaceholderText = "ZIP con boot.ini, logo.bmp y los DTB de esa consola"
            };
            p.Controls.Add(txtCustomBootPackage);
            btnBrowseBootPackage = new Button
            {
                Text = "Elegir ZIP…",
                Location = new Point(464, 151),
                Size = new Size(91, 27),
                Enabled = false,
                FlatStyle = FlatStyle.Flat
            };
            btnBrowseBootPackage.Click += delegate
            {
                using (var dialog = new OpenFileDialog { Filter = "Paquete BOOT (*.zip)|*.zip", Title = "Elige el paquete BOOT de tu consola" })
                    if (dialog.ShowDialog(this) == DialogResult.OK) txtCustomBootPackage.Text = dialog.FileName;
            };
            p.Controls.Add(btnBrowseBootPackage);

            chkBootFiles = new CheckBox
            {
                Text = "Instalar BOOT del perfil (boot.ini, logo.bmp, DTB e Image si está incluido)",
                Checked = true,
                Location = new Point(24, 187),
                Size = new Size(530, 26)
            };
            p.Controls.Add(chkBootFiles);

            chkPrepEasyRoms = new CheckBox
            {
                Text = "Preparar carpetas en EASYROMS (ports, widgets, portadas de emuladores)",
                Checked = true,
                Location = new Point(24, 215),
                Size = new Size(530, 26)
            };
            p.Controls.Add(chkPrepEasyRoms);

            p.Controls.Add(new Label
            {
                Text = "En detección automática, el BOOT solo se reemplaza si coincide el DTB del dispositivo.\nPara otro modelo, selecciona un ZIP BOOT propio; si no coincide, se conserva el BOOT original.",
                Location = new Point(24, 248),
                Size = new Size(530, 34),
                ForeColor = Color.FromArgb(100, 116, 134),
                Font = new Font("Segoe UI", 8f)
            });
        }

        private void BuildStep3()
        {
            var p = pages[2];
            p.Controls.Add(new Label
            {
                Text = "Paso 3: Aplicando cambios en la tarjeta SD...",
                Font = new Font("Segoe UI", 12f, FontStyle.Bold),
                ForeColor = Color.FromArgb(24, 30, 40),
                Location = new Point(20, 18),
                AutoSize = true
            });

            progBar = new ProgressBar { Location = new Point(20, 56), Size = new Size(536, 22) };
            p.Controls.Add(progBar);

            txtLog = new RichTextBox
            {
                Location = new Point(20, 90),
                Size = new Size(536, 178),
                ReadOnly = true,
                BackColor = Color.FromArgb(248, 251, 255),
                BorderStyle = BorderStyle.FixedSingle,
                Font = new Font("Consolas", 8.5f)
            };
            p.Controls.Add(txtLog);
        }

        private void BuildStep4()
        {
            var p = pages[3];
            p.Controls.Add(new Label
            {
                Text = "¡Proceso completado!",
                Font = new Font("Segoe UI", 15f, FontStyle.Bold),
                ForeColor = Color.FromArgb(42, 148, 96),
                Location = new Point(24, 24),
                AutoSize = true
            });

            lblDoneSummary = new Label
            {
                Location = new Point(24, 72),
                Size = new Size(528, 180),
                Font = new Font("Segoe UI", 10f),
                ForeColor = Color.FromArgb(40, 52, 68)
            };
            p.Controls.Add(lblDoneSummary);
        }

        private TextBox AddRow(Panel p, string label, int y)
        {
            p.Controls.Add(new Label { Text = label, Location = new Point(20, y + 4), Size = new Size(155, 22) });
            var txt = new TextBox { Location = new Point(180, y), Size = new Size(295, 24) };
            var btn = new Button { Text = "...", Location = new Point(484, y - 1), Size = new Size(72, 26) };
            btn.Click += delegate
            {
                using (var dlg = new FolderBrowserDialog())
                    if (dlg.ShowDialog() == DialogResult.OK) txt.Text = dlg.SelectedPath;
            };
            p.Controls.Add(txt);
            p.Controls.Add(btn);
            return txt;
        }

        private void AutoDetectDrives()
        {
            string foundBoot = "";
            string foundRoms = "";
            foreach (var d in DriveInfo.GetDrives())
            {
                if (!d.IsReady || d.DriveType != DriveType.Removable) continue;
                string root = d.RootDirectory.FullName;
                if (File.Exists(Path.Combine(root, "boot.ini"))) foundBoot = root;
                if (Directory.Exists(Path.Combine(root, "ports")) || Directory.Exists(Path.Combine(root, "tools")) || Directory.Exists(Path.Combine(root, "gba")))
                    foundRoms = root;
            }
            if (string.IsNullOrEmpty(foundBoot) && File.Exists(@"D:\boot.ini")) foundBoot = @"D:\";
            if (!string.IsNullOrEmpty(foundBoot)) txtBoot.Text = foundBoot;
            if (!string.IsNullOrEmpty(foundRoms)) txtRoms.Text = foundRoms;

            lblDetectStatus.Text = string.Format("BOOT: {0}   |   EASYROMS: {1}",
                string.IsNullOrEmpty(txtBoot.Text) ? "No detectado" : txtBoot.Text,
                string.IsNullOrEmpty(txtRoms.Text) ? "No detectado" : txtRoms.Text);
            if (!string.IsNullOrEmpty(txtBoot.Text))
            {
                string detectedDtb = ReferencedDtbName(Path.Combine(txtBoot.Text, "boot.ini"));
                if (!string.IsNullOrEmpty(detectedDtb)) lblDetectStatus.Text += "   |   DTB: " + detectedDtb;
            }
        }

        private void ShowStep(int step)
        {
            currentStep = step;
            for (int i = 0; i < 4; i++)
            {
                pages[i].Visible = (i == step);
                if (i == step)
                {
                    stepPills[i].BackColor = Color.FromArgb(88, 174, 248);
                    stepPills[i].ForeColor = Color.White;
                }
                else if (i < step)
                {
                    stepPills[i].BackColor = Color.FromArgb(215, 238, 255);
                    stepPills[i].ForeColor = Color.FromArgb(40, 110, 180);
                }
                else
                {
                    stepPills[i].BackColor = Color.FromArgb(236, 242, 250);
                    stepPills[i].ForeColor = Color.FromArgb(100, 115, 134);
                }
            }

            btnBack.Visible = (step == 1);
            if (step == 0) btnNext.Text = "Siguiente >";
            else if (step == 1) btnNext.Text = rbModeMadora.Checked ? "Instalar ahora" : "Restaurar ahora";
            else if (step == 2) { btnNext.Enabled = false; btnNext.Text = "Procesando..."; }
            else { btnNext.Enabled = true; btnNext.Text = "Cerrar"; }
        }

        private void OnNextClick(object sender, EventArgs e)
        {
            if (currentStep == 0) ShowStep(1);
            else if (currentStep == 1)
            {
                ShowStep(2);
                RunInstall();
                ShowStep(3);
            }
            else if (currentStep == 3) Close();
        }

        private void Log(string msg)
        {
            txtLog.AppendText(msg + "\n");
            txtLog.ScrollToCaret();
            Application.DoEvents();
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

        private static string FindBootPackageRoot(string packageDirectory)
        {
            Func<string, bool> isBootRoot = delegate(string dir)
            {
                return File.Exists(Path.Combine(dir, "boot.ini")) && File.Exists(Path.Combine(dir, "logo.bmp"));
            };
            if (isBootRoot(packageDirectory)) return packageDirectory;
            string directBoot = Path.Combine(packageDirectory, "boot");
            if (Directory.Exists(directBoot) && isBootRoot(directBoot)) return directBoot;

            string match = null;
            foreach (string ini in Directory.GetFiles(packageDirectory, "boot.ini", SearchOption.AllDirectories))
            {
                string dir = Path.GetDirectoryName(ini);
                if (!isBootRoot(dir)) continue;
                if (match != null) throw new InvalidDataException("el ZIP contiene varios perfiles BOOT; incluye solo el de una consola por paquete");
                match = dir;
            }
            if (match == null) throw new InvalidDataException("el ZIP necesita boot.ini y logo.bmp en la raíz o dentro de una carpeta boot");
            return match;
        }

        private static string ReferencedDtbName(string bootIniPath)
        {
            if (!File.Exists(bootIniPath)) return "";
            string content = File.ReadAllText(bootIniPath);
            Match match = Regex.Match(content, @"[A-Za-z0-9_.-]+\.dtb", RegexOptions.IgnoreCase);
            return match.Success ? Path.GetFileName(match.Value) : "";
        }

        private static void ValidateBootPackage(string bootRoot)
        {
            if (!File.Exists(Path.Combine(bootRoot, "boot.ini")) || !File.Exists(Path.Combine(bootRoot, "logo.bmp")))
                throw new InvalidDataException("faltan boot.ini o logo.bmp en el perfil BOOT");
            string dtb = ReferencedDtbName(Path.Combine(bootRoot, "boot.ini"));
            if (string.IsNullOrEmpty(dtb) || !File.Exists(Path.Combine(bootRoot, dtb)))
                throw new InvalidDataException("el boot.ini debe apuntar a un archivo DTB incluido en el mismo paquete");
        }

        private static void ValidateCustomBootPackage(string bootRoot)
        {
            ValidateBootPackage(bootRoot);
            string ini = File.ReadAllText(Path.Combine(bootRoot, "boot.ini"));
            if (Regex.IsMatch(ini, @"\bImage\b", RegexOptions.IgnoreCase) && !File.Exists(Path.Combine(bootRoot, "Image")))
                throw new InvalidDataException("el boot.ini carga Image, pero el ZIP no lo incluye");
            if (Regex.IsMatch(ini, @"\buInitrd\b", RegexOptions.IgnoreCase) && !File.Exists(Path.Combine(bootRoot, "uInitrd")))
                throw new InvalidDataException("el boot.ini carga uInitrd, pero el ZIP no lo incluye");
            using (var stream = File.OpenRead(Path.Combine(bootRoot, "logo.bmp")))
            {
                if (stream.Length < 2 || stream.ReadByte() != 'B' || stream.ReadByte() != 'M')
                    throw new InvalidDataException("logo.bmp no es una imagen BMP válida");
            }
        }

        private static bool MatchesCurrentBoot(string currentBoot, string profileBoot)
        {
            string currentDtb = ReferencedDtbName(Path.Combine(currentBoot, "boot.ini"));
            string profileDtb = ReferencedDtbName(Path.Combine(profileBoot, "boot.ini"));
            return !string.IsNullOrEmpty(currentDtb) &&
                   string.Equals(currentDtb, profileDtb, StringComparison.OrdinalIgnoreCase) &&
                   File.Exists(Path.Combine(profileBoot, currentDtb));
        }

        private void RunInstall()
        {
            txtLog.Clear();
            progBar.Value = 10;
            string appDir = AppDomain.CurrentDomain.BaseDirectory;
            string bootSrc = Path.Combine(appDir, "boot");
            string bootUpdateTemp = "";
            string customBootTemp = "";
            bool bootApplied = false;
            string boot = txtBoot.Text.Trim();
            string roms = txtRoms.Text.Trim();

            try
            {
                if (rbModeRestoreEs.Checked)
                {
                    Log("[1/2] Restaurando BOOT original (.bak)...");
                    if (Directory.Exists(boot))
                    {
                        if (File.Exists(Path.Combine(boot, "boot.ini.bak")))
                        {
                            WriteUnixLf(Path.Combine(boot, "boot.ini.bak"), Path.Combine(boot, "boot.ini"));
                            Log("  OK: boot.ini restaurado.");
                        }
                        if (File.Exists(Path.Combine(boot, "logo.bmp.bak")))
                        {
                            File.Copy(Path.Combine(boot, "logo.bmp.bak"), Path.Combine(boot, "logo.bmp"), true);
                            Log("  OK: logo.bmp restaurado.");
                        }
                        foreach (var f in Directory.GetFiles(boot, "*.dtb.bak"))
                        {
                            File.Copy(f, f.Substring(0, f.Length - 4), true);
                            Log("  OK: DTB restaurado -> " + Path.GetFileName(f));
                        }
                    }
                    progBar.Value = 60;
                    Log("[2/2] Marcando auto-restauracion de EmulationStation...");
                    if (Directory.Exists(roms))
                    {
                        string dstMadora = Path.Combine(roms, "madora");
                        Directory.CreateDirectory(dstMadora);
                        File.WriteAllText(Path.Combine(dstMadora, "restore_es.flag"), "1");
                        Log("  OK: restore_es.flag creado. Al encender volvera EmulationStation.");
                    }
                    progBar.Value = 100;
                    lblDoneSummary.Text = "Se restauro tu configuracion original.\n\nAl encender la consola volveras automaticamente a EmulationStation.";
                    return;
                }

                // Install / Update Madora
                bool useCustomBoot = chkBootFiles.Checked && cmbConsoleProfile.SelectedIndex == 2;
                if (useCustomBoot)
                {
                    if (string.IsNullOrWhiteSpace(txtCustomBootPackage.Text) || !File.Exists(txtCustomBootPackage.Text))
                        throw new InvalidDataException("elige el ZIP BOOT de la consola seleccionada");
                    customBootTemp = Path.Combine(Path.GetTempPath(), "madora-console-" + Guid.NewGuid().ToString("N"));
                    Directory.CreateDirectory(customBootTemp);
                    ZipFile.ExtractToDirectory(txtCustomBootPackage.Text, customBootTemp);
                    bootSrc = FindBootPackageRoot(customBootTemp);
                    ValidateCustomBootPackage(bootSrc);
                    Log("  OK: Perfil BOOT personalizado validado.");
                }

                if (chkBootFiles.Checked && Directory.Exists(boot) && Directory.Exists(roms))
                {
                    if (!useCustomBoot)
                    {
                        string bootZip = Path.Combine(Path.GetTempPath(), "madora-boot-" + Guid.NewGuid().ToString("N") + ".zip");
                        string extractDir = Path.Combine(Path.GetTempPath(), "madora-boot-" + Guid.NewGuid().ToString("N"));
                        try
                        {
                            ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072;
                            using (var wc = new WebClient())
                            {
                                wc.Headers.Add("User-Agent", "MadoraInstaller/2.0");
                                wc.DownloadFile("https://github.com/miguelamumay1-debug/MADORA.UI/releases/latest/download/madora-boot.zip", bootZip);
                            }
                            if (!File.Exists(bootZip) || new FileInfo(bootZip).Length < 1000)
                                throw new InvalidDataException("el paquete BOOT llegó vacío");
                            Directory.CreateDirectory(extractDir);
                            ZipFile.ExtractToDirectory(bootZip, extractDir);
                            bootSrc = FindBootPackageRoot(extractDir);
                            ValidateBootPackage(bootSrc);
                            bootUpdateTemp = extractDir;
                            Log("  OK: Perfiles BOOT descargados desde GitHub.");
                        }
                        catch (Exception bootEx)
                        {
                            if (Directory.Exists(extractDir)) Directory.Delete(extractDir, true);
                            Log("  [AVISO] Se usarán los archivos BOOT locales (" + bootEx.Message + ").");
                        }
                        finally
                        {
                            if (File.Exists(bootZip)) File.Delete(bootZip);
                        }
                    }
                }

                if (chkBootFiles.Checked && Directory.Exists(boot))
                {
                    bool profileValid = false;
                    try { ValidateBootPackage(bootSrc); profileValid = true; }
                    catch (Exception) { profileValid = false; }
                    bool applyBoot = profileValid && (useCustomBoot || cmbConsoleProfile.SelectedIndex == 1 || MatchesCurrentBoot(boot, bootSrc));
                    if (!applyBoot)
                    {
                        Log("[1/4] Perfil no disponible o consola no identificada; se conserva su BOOT original.");
                    }
                    else
                    {
                    Log("[1/4] Instalando perfil BOOT (boot.ini + logo.bmp + Image + DTB)...");
                    string dstIni = Path.Combine(boot, "boot.ini");
                    if (File.Exists(dstIni) && !File.Exists(dstIni + ".bak")) File.Copy(dstIni, dstIni + ".bak", false);
                    if (File.Exists(Path.Combine(bootSrc, "boot.ini"))) WriteUnixLf(Path.Combine(bootSrc, "boot.ini"), dstIni);

                    string dstLogo = Path.Combine(boot, "logo.bmp");
                    if (File.Exists(dstLogo) && !File.Exists(dstLogo + ".bak")) File.Copy(dstLogo, dstLogo + ".bak", false);
                    if (File.Exists(Path.Combine(bootSrc, "logo.bmp"))) File.Copy(Path.Combine(bootSrc, "logo.bmp"), dstLogo, true);

                    string srcImg = Path.Combine(bootSrc, "Image");
                    string dstImg = Path.Combine(boot, "Image");
                    if (File.Exists(srcImg) && (!File.Exists(dstImg) || new FileInfo(srcImg).Length != new FileInfo(dstImg).Length))
                    {
                        if (File.Exists(dstImg) && !File.Exists(dstImg + ".bak")) File.Copy(dstImg, dstImg + ".bak", false);
                        File.Copy(srcImg, dstImg, true);
                    }

                    foreach (var f in Directory.GetFiles(bootSrc, "*.dtb"))
                    {
                        string dstDtb = Path.Combine(boot, Path.GetFileName(f));
                        if (File.Exists(dstDtb) && !File.Exists(dstDtb + ".bak")) File.Copy(dstDtb, dstDtb + ".bak", false);
                        File.Copy(f, dstDtb, true);
                    }
                    bootApplied = true;
                    if (!string.IsNullOrEmpty(bootUpdateTemp) && Directory.Exists(bootUpdateTemp))
                    {
                        Directory.Delete(bootUpdateTemp, true);
                        bootUpdateTemp = "";
                    }
                    Log("  OK: BOOT del perfil aplicado; archivos originales respaldados como .bak.");
                    }
                }
                progBar.Value = 35;

                if (Directory.Exists(roms))
                {
                    if (chkPrepEasyRoms.Checked)
                    {
                        Log("[2/4] Preparando estructura EASYROMS para Ports, Emuladores y Widgets...");
                        Directory.CreateDirectory(Path.Combine(roms, "ports", "imgs"));
                        Directory.CreateDirectory(Path.Combine(roms, "madora", "widgets"));
                        Directory.CreateDirectory(Path.Combine(roms, "madora", "covers"));
                        Directory.CreateDirectory(Path.Combine(roms, "madora", "wallpapers"));
                        Directory.CreateDirectory(Path.Combine(roms, "madora", "logos"));
                        Directory.CreateDirectory(Path.Combine(roms, "madora", "backgrounds"));
                        Directory.CreateDirectory(Path.Combine(roms, "madora", "music"));
                        string[] emus = { "gba", "gbc", "gb", "snes", "nes", "n64", "nds", "psx", "psp", "megadrive", "arcade" };
                        foreach (var em in emus)
                        {
                            string sysP = Path.Combine(roms, em);
                            if (Directory.Exists(sysP)) Directory.CreateDirectory(Path.Combine(sysP, "images"));
                        }
                        Log("  OK: Carpetas listas.");
                    }
                    progBar.Value = 65;

                    Log("[3/4] Descargando ultima version de Madora UI desde GitHub...");
                    string dstMadora = Path.Combine(roms, "madora");
                    Directory.CreateDirectory(dstMadora);
                    if (File.Exists(Path.Combine(dstMadora, "restore_es.flag"))) File.Delete(Path.Combine(dstMadora, "restore_es.flag"));

                    if (Directory.Exists(Path.Combine(appDir, "assets")))
                        CopyDir(Path.Combine(appDir, "assets"), Path.Combine(dstMadora, "assets"));

                    // Refresh UI resources from the same GitHub release as the ARM64 binary.
                    string assetZip = Path.Combine(dstMadora, "madora-assets.zip");
                    try
                    {
                        ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072;
                        using (var wc = new WebClient())
                        {
                            wc.Headers.Add("User-Agent", "MadoraInstaller/1.0");
                            wc.DownloadFile("https://github.com/miguelamumay1-debug/MADORA.UI/releases/latest/download/madora-assets.zip", assetZip + ".tmp");
                        }
                        if (File.Exists(assetZip + ".tmp") && new FileInfo(assetZip + ".tmp").Length > 1000)
                        {
                            File.Copy(assetZip + ".tmp", assetZip, true);
                            File.Delete(assetZip + ".tmp");
                            string assetDir = Path.Combine(dstMadora, "assets");
                            if (Directory.Exists(assetDir)) Directory.Delete(assetDir, true);
                            ZipFile.ExtractToDirectory(assetZip, dstMadora);
                            File.Delete(assetZip);
                            Log("  OK: Recursos visuales actualizados desde GitHub.");
                        }
                    }
                    catch (Exception assetEx)
                    {
                        if (File.Exists(assetZip + ".tmp")) File.Delete(assetZip + ".tmp");
                        Log("  [AVISO] Se conservaron los recursos locales (" + assetEx.Message + ").");
                    }

                    string localBin = Path.Combine(appDir, "madora-ui");
                    bool downloaded = false;
                    try
                    {
                        ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072; // TLS 1.2
                        using (var wc = new WebClient())
                        {
                            wc.Headers.Add("User-Agent", "MadoraInstaller/1.0");
                            string url = "https://github.com/miguelamumay1-debug/MADORA.UI/releases/latest/download/madora-ui";
                            wc.DownloadFile(url, localBin + ".tmp");
                            if (File.Exists(localBin + ".tmp") && new FileInfo(localBin + ".tmp").Length > 10000)
                            {
                                File.Copy(localBin + ".tmp", localBin, true);
                                File.Delete(localBin + ".tmp");
                                downloaded = true;
                                Log("  OK: Ultima version ARM64 descargada automaticamente.");
                            }
                        }
                    }
                    catch (Exception dlEx)
                    {
                        Log("  [AVISO] No se pudo descargar online (" + dlEx.Message + "); buscando copia local...");
                    }

                    string bin2 = Path.Combine(appDir, "dist", "madora", "madora-ui");
                    string dlDir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Downloads");
                    string bin3 = Path.Combine(dlDir, "madora-ui");
                    string bin4 = Path.Combine(dlDir, "madora-ui-arm64", "madora-ui");
                    string foundBin = "";
                    foreach (var cand in new[] { localBin, bin2, bin3, bin4 })
                    {
                        if (File.Exists(cand)) { foundBin = cand; break; }
                    }
                    if (!string.IsNullOrEmpty(foundBin))
                    {
                        File.Copy(foundBin, Path.Combine(dstMadora, "madora-ui"), true);
                        Log("  OK: Binario ARM64 instalado en la SD" + (downloaded ? " (actualizado)." : " (copia local)."));
                    }
                    else
                    {
                        Log("  [ERROR] No se encontro 'madora-ui' ni se pudo descargar.");
                        MessageBox.Show(
                            "No se pudo descargar 'madora-ui' de GitHub Releases ni se encontro una copia local.\nVerifica que el ultimo build en GitHub Actions haya terminado.",
                            "Falta binario ARM64",
                            MessageBoxButtons.OK,
                            MessageBoxIcon.Warning);
                    }
                    try
                    {
                        string versionPath = Path.Combine(dstMadora, "version.txt");
                        using (var wc = new WebClient())
                        {
                            wc.Headers.Add("User-Agent", "MadoraInstaller/2.0");
                            wc.DownloadFile("https://github.com/miguelamumay1-debug/MADORA.UI/releases/latest/download/version.txt", versionPath + ".tmp");
                        }
                        if (File.Exists(versionPath + ".tmp") && new FileInfo(versionPath + ".tmp").Length > 0)
                        {
                            File.Copy(versionPath + ".tmp", versionPath, true);
                            File.Delete(versionPath + ".tmp");
                        }
                    }
                    catch (Exception versionEx)
                    {
                        if (File.Exists(Path.Combine(dstMadora, "version.txt.tmp"))) File.Delete(Path.Combine(dstMadora, "version.txt.tmp"));
                        Log("  [AVISO] No se pudo registrar la versión instalada (" + versionEx.Message + ").");
                    }
                    File.WriteAllText(Path.Combine(dstMadora, "update.flag"), "1");
                    progBar.Value = 85;

                    Log("[4/4] Instalando scripts auto-activables en EASYROMS\\tools...");
                    string toolsDir = Path.Combine(roms, "tools");
                    Directory.CreateDirectory(toolsDir);
                    string srcScripts = Path.Combine(appDir, "installer", "scripts");
                    if (Directory.Exists(srcScripts))
                    {
                        foreach (var s in Directory.GetFiles(srcScripts, "*.sh"))
                            WriteUnixLf(s, Path.Combine(toolsDir, Path.GetFileName(s)));
                    }
                    string srcPorts = Path.Combine(appDir, "installer", "ports");
                    if (Directory.Exists(srcPorts))
                    {
                        foreach (var p in Directory.GetFiles(srcPorts, "*.sh"))
                        {
                            string dstP = Path.Combine(roms, "ports", Path.GetFileName(p));
                            if (!File.Exists(dstP)) WriteUnixLf(p, dstP);
                        }
                    }
                    Log("  OK: Todo instalado.");
                }
                progBar.Value = 100;

                lblDoneSummary.Text =
                    "Madora UI quedó instalada en la tarjeta SD. " +
                    (bootApplied ? "El perfil BOOT/DTB elegido también se aplicó." : "Se conservó el BOOT original de la consola.") + "\n\n" +
                    "• Si es la PRIMERA VEZ: enciende la consola y entra una sola vez a\n" +
                    "  Options → Tools → Activar Madora UI.\n\n" +
                    "• A partir de ahí, todas las actualizaciones futuras o restauraciones\n" +
                    "  se aplicarán automáticamente al encender.";
            }
            catch (Exception ex)
            {
                Log("[ERROR] " + ex.Message);
                lblDoneSummary.Text = "Ocurrió un error: " + ex.Message;
            }
            finally
            {
                if (!string.IsNullOrEmpty(bootUpdateTemp) && Directory.Exists(bootUpdateTemp)) Directory.Delete(bootUpdateTemp, true);
                if (!string.IsNullOrEmpty(customBootTemp) && Directory.Exists(customBootTemp)) Directory.Delete(customBootTemp, true);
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
