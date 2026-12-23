using SharpCompress.Archives;
using SharpCompress.Archives.SevenZip;
using SharpCompress.Compressors.Xz;
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Management;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;

namespace MadoraInstaller
{
    internal sealed class InstallDisk
    {
        public int Index;
        public long Size;
        public string Model;
        public string Interface;
        public string DeviceId;
        public override string ToString() => string.Format("Disco {0} · {1:0.0} GB · {2} · {3}", Index, Size / 1e9, Model, Interface);
    }

    internal sealed class BootProfile
    {
        public string Name;
        public string Directory;
        public string BootIni;
        public string Dtb;
        public override string ToString() => Name + " — " + Dtb;
    }

    internal sealed class ImageInstaller : IDisposable
    {
        private readonly string workDir;
        private readonly string imagePath;
        private readonly string bootPartitionPath;
        private Fat32Reader bootFat;

        public string RawImagePath => imagePath;
        public IReadOnlyList<BootProfile> Profiles { get; private set; }

        public ImageInstaller(string source, string workDir, Action<string> log, Action<int> progress)
        {
            this.workDir = workDir;
            Directory.CreateDirectory(workDir);
            bool rawImage = source.EndsWith(".img", StringComparison.OrdinalIgnoreCase);
            string tempRoot = Path.GetPathRoot(workDir);
            long freeBytes = new DriveInfo(tempRoot).AvailableFreeSpace;
            if (!rawImage && freeBytes < 15L * 1024 * 1024 * 1024)
                throw new IOException("Se necesitan al menos 15 GB libres en " + tempRoot + " para descomprimir la imagen de 12 GB.");
            imagePath = rawImage ? source : Path.Combine(workDir, "madora-doggy.img");
            bootPartitionPath = Path.Combine(workDir, "arkos-boot-partition.bin");
            if (rawImage)
            {
                log("Imagen IMG seleccionada; se usará directamente, sin pedir archivos adicionales.");
            }
            else
            {
                string xzPath = Path.Combine(workDir, "arkos-base.img.xz");
                string archivePath = PrepareArchive(source, xzPath, log, progress);
                if (!string.IsNullOrEmpty(archivePath)) xzPath = archivePath;
                log("Descomprimiendo la imagen de ArkOS4Clone; esto puede tardar unos minutos...");
                using (var input = File.OpenRead(xzPath))
                using (var xz = new XZStream(input))
                using (var output = new FileStream(imagePath, FileMode.CreateNew, FileAccess.Write, FileShare.None, 8 * 1024 * 1024, FileOptions.SequentialScan))
                {
                    CopyStream(xz, output, (done, total) => progress(total > 0 ? (int)Math.Min(24, done * 24 / total) : 12));
                    output.Flush(true);
                }
                if (File.Exists(xzPath) && !string.Equals(xzPath, source, StringComparison.OrdinalIgnoreCase)) File.Delete(xzPath);
            }
            if (new FileInfo(imagePath).Length < 1024L * 1024 * 1024) throw new InvalidDataException("La imagen descomprimida es demasiado pequeña; no parece una imagen ArkOS4Clone válida.");

            var partitions = ReadPartitions(imagePath);
            var boot = partitions.FirstOrDefault(x => x.Type == 0x0B || x.Type == 0x0C || x.Type == 0x0E);
            if (boot == null || boot.Length < 64 * 1024 * 1024) throw new InvalidDataException("No encontré la partición BOOT FAT32 de ArkOS4Clone.");
            using (var sourceImage = File.OpenRead(imagePath))
            using (var destination = new FileStream(bootPartitionPath, FileMode.CreateNew, FileAccess.Write, FileShare.None))
            {
                sourceImage.Position = boot.Offset;
                CopyExactly(sourceImage, destination, boot.Length);
            }
            bootFat = new Fat32Reader(bootPartitionPath);
            Profiles = bootFat.FindProfiles();
            if (Profiles.Count == 0) throw new InvalidDataException("La imagen no contiene perfiles DTB legibles en BOOT/consoles.");
            if (!bootFat.Exists("expandtoexfat.sh")) throw new InvalidDataException("No encontré el primer arranque que prepara EASYROMS; se canceló para no crear una tarjeta incompleta.");
            log("Imagen comprobada: " + Profiles.Count + " perfiles de consola/DTB disponibles.");
            progress(28);
        }

        private static string PrepareArchive(string source, string extractedXz, Action<string> log, Action<int> progress)
        {
            if (source.EndsWith(".img.xz", StringComparison.OrdinalIgnoreCase)) return source;
            if (!source.EndsWith(".7z.001", StringComparison.OrdinalIgnoreCase)) throw new InvalidDataException("Elige ArkOS4Clone-…img.xz o la primera parte .7z.001. Las demás partes deben estar en la misma carpeta.");

            string baseName = source.Substring(0, source.Length - 3);
            var parts = new List<string>();
            for (int i = 1; ; i++)
            {
                string part = baseName + i.ToString("000");
                if (!File.Exists(part)) break;
                parts.Add(part);
            }
            if (parts.Count < 2) throw new FileNotFoundException("Falta una parte de ArkOS4Clone. Deja .7z.001 y .7z.002 juntas.");

            string joined = Path.Combine(Path.GetDirectoryName(extractedXz), "arkos-base.7z");
            log("Uniendo " + parts.Count + " partes del archivo de ArkOS4Clone...");
            using (var output = new FileStream(joined, FileMode.CreateNew, FileAccess.Write, FileShare.None, 4 * 1024 * 1024, FileOptions.SequentialScan))
            {
                for (int i = 0; i < parts.Count; i++)
                {
                    using (var input = File.OpenRead(parts[i])) CopyStream(input, output, null);
                    progress(3 + (i + 1) * 5 / parts.Count);
                }
            }

            try
            {
                using (var archive = SevenZipArchive.OpenArchive(joined))
                {
                    var entry = archive.Entries.FirstOrDefault(x => !x.IsDirectory && x.Key.EndsWith(".img.xz", StringComparison.OrdinalIgnoreCase));
                    if (entry == null) throw new InvalidDataException("El archivo 7z no contiene la imagen .img.xz esperada.");
                    log("Verificando y extrayendo " + entry.Key + "...");
                    using (var input = entry.OpenEntryStream())
                    using (var output = new FileStream(extractedXz, FileMode.CreateNew, FileAccess.Write, FileShare.None, 4 * 1024 * 1024, FileOptions.SequentialScan))
                        CopyStream(input, output, null);
                }
            }
            finally { if (File.Exists(joined)) File.Delete(joined); }
            progress(10);
            return extractedXz;
        }

        public void ApplyToDisk(InstallDisk disk, BootProfile profile, string madoraBundle, Action<string> log, Action<int> progress)
        {
            long imageSize = new FileInfo(imagePath).Length;
            if (disk.Size < imageSize) throw new InvalidDataException("La SD seleccionada es menor que la imagen ArkOS4Clone (" + (imageSize / 1e9).ToString("0.0") + " GB).");
            if (profile == null || !Profiles.Any(x => x.Directory == profile.Directory)) throw new InvalidDataException("Selecciona un perfil DTB de la imagen antes de continuar.");

            InstallDisk currentDisk = GetAvailableDisks().FirstOrDefault(x => x.Index == disk.Index);
            if (currentDisk == null || currentDisk.Size != disk.Size || !string.Equals(currentDisk.DeviceId, disk.DeviceId, StringComparison.OrdinalIgnoreCase))
                throw new IOException("La tarjeta cambió o se desconectó. Actualiza la lista y confirma de nuevo el disco antes de borrar nada.");

            log("Preparando el disco " + disk.Index + " para escribir la imagen...");
            RunDiskPart("select disk " + disk.Index + Environment.NewLine + "attributes disk clear readonly" + Environment.NewLine + "clean");
            using (var handle = CreateFile("\\\\.\\PhysicalDrive" + disk.Index, 0x40000000, 0x3, IntPtr.Zero, 3, 0x80, IntPtr.Zero))
            {
                if (handle.IsInvalid) throw new IOException("Windows no pudo abrir la SD para escritura directa. Ejecuta el instalador como administrador y comprueba que la tarjeta no esté en uso.", Marshal.GetExceptionForHR(Marshal.GetHRForLastWin32Error()));
                using (var target = new FileStream(handle, FileAccess.Write, 8 * 1024 * 1024, false))
                using (var input = new FileStream(imagePath, FileMode.Open, FileAccess.Read, FileShare.Read, 8 * 1024 * 1024, FileOptions.SequentialScan))
                {
                    log("Escribiendo ArkOS4Clone en la SD. No la retires...");
                    byte[] buffer = new byte[8 * 1024 * 1024];
                    long written = 0;
                    int count;
                    while ((count = input.Read(buffer, 0, buffer.Length)) > 0)
                    {
                        target.Write(buffer, 0, count);
                        written += count;
                        progress(28 + (int)(written * 57 / imageSize));
                        if (written % (256L * 1024 * 1024) < buffer.Length) log("Escritura: " + (written * 100 / imageSize) + "%");
                    }
                    target.Flush(true);
                }
            }

            log("Comprobando la grabación leyendo la SD completa...");
            VerifyWrittenImage(disk.Index, imageSize, log, progress);

            string letter = AssignBootLetter(disk.Index);
            try
            {
                string bootRoot = letter + @":\";
                WaitForFile(Path.Combine(bootRoot, "firstboot.sh"));
                if (!File.Exists(Path.Combine(bootRoot, "expandtoexfat.sh"))) throw new InvalidDataException("La SD se escribió, pero no aparece expandtoexfat.sh en BOOT.");
                log("Aplicando perfil DTB: " + profile + "...");
                ApplyBootProfile(bootRoot, profile, Path.Combine(madoraBundle, "assets", "boot", "madora-doggy.bmp"), log);
                InstallMadoraBootstrap(bootRoot, madoraBundle);
                PatchFirstBoot(bootRoot, log);
                progress(98);
                log("BOOT configurado. Madora sobrevivirá el formateo de EASYROMS y arrancará después del primer inicio.");
            }
            finally { RemoveBootLetter(disk.Index, letter); }
            progress(100);
        }

        private void VerifyWrittenImage(int disk, long imageSize, Action<string> log, Action<int> progress)
        {
            using (var handle = CreateFile("\\\\.\\PhysicalDrive" + disk, 0x80000000, 0x3, IntPtr.Zero, 3, 0x80, IntPtr.Zero))
            {
                if (handle.IsInvalid) throw new IOException("La imagen se escribió, pero Windows no pudo releer la SD para verificarla. No se marcará como instalación correcta; revisa el lector y la tarjeta.", Marshal.GetExceptionForHR(Marshal.GetHRForLastWin32Error()));
                using (var target = new FileStream(handle, FileAccess.Read, 8 * 1024 * 1024, false))
                using (var source = new FileStream(imagePath, FileMode.Open, FileAccess.Read, FileShare.Read, 8 * 1024 * 1024, FileOptions.SequentialScan))
                {
                    byte[] expected = new byte[8 * 1024 * 1024];
                    byte[] actual = new byte[8 * 1024 * 1024];
                    long offset = 0;
                    while (offset < imageSize)
                    {
                        int wanted = (int)Math.Min(expected.Length, imageSize - offset);
                        int sourceCount = ReadBlock(source, expected, wanted);
                        int targetCount = ReadBlock(target, actual, wanted);
                        if (sourceCount != wanted || targetCount != wanted)
                            throw new IOException("La SD devolvió menos datos de los escritos en el byte " + offset + ". La tarjeta o el lector no completó la grabación.");
                        for (int i = 0; i < wanted; i++)
                            if (expected[i] != actual[i])
                                throw new IOException("La verificación encontró datos distintos en el byte " + (offset + i) + ". La SD no quedó grabada de forma fiable; no la uses para arrancar.");
                        offset += wanted;
                        progress(86 + (int)(offset * 10 / imageSize));
                        if (offset % (1024L * 1024 * 1024) < wanted) log("Verificación de la SD: " + (offset * 100 / imageSize) + "%");
                    }
                }
            }
            log("Verificación completa: todos los datos de la SD coinciden con la imagen fuente.");
        }

        private static int ReadBlock(Stream stream, byte[] buffer, int wanted)
        {
            int total = 0;
            while (total < wanted)
            {
                int count = stream.Read(buffer, total, wanted - total);
                if (count == 0) break;
                total += count;
            }
            return total;
        }

        private void ApplyBootProfile(string bootRoot, BootProfile profile, string madoraLogoPath, Action<string> log)
        {
            string stem = profile.Directory.TrimEnd('/');
            string ini = bootFat.ReadText(stem + "/boot.ini");
            string dtbName = profile.Dtb;
            byte[] dtb = bootFat.ReadAllBytes(stem + "/" + dtbName);
            string logoPath = "consoles/logo/480P/logo.bmp";
            byte[] logo = bootFat.ReadAllBytes(logoPath);
            if (dtb.Length < 4096 || logo.Length < 10000) throw new InvalidDataException("Los archivos DTB/logo del perfil elegido están incompletos.");
            if (File.Exists(madoraLogoPath))
            {
                byte[] customLogo = File.ReadAllBytes(madoraLogoPath);
                if (customLogo.Length < 10000 || customLogo[0] != (byte)'B' || customLogo[1] != (byte)'M')
                    throw new InvalidDataException("El logo Madora del paquete no es un BMP válido.");
                if (HasBmpDimensions(customLogo, logo))
                {
                    logo = customLogo;
                    log("Logo Madora Doggy compatible con la resolución del perfil " + profile.Name + ".");
                }
                else log("Este perfil usa otro tamaño de pantalla; se conserva el logo de arranque original.");
            }

            WriteBackup(bootRoot, "boot.ini", Encoding.UTF8.GetBytes(ini.Replace("\r\n", "\n").Replace("\r", "\n")));
            WriteBackup(bootRoot, "logo.bmp", logo);
            WriteBackup(bootRoot, dtbName, dtb);
            File.WriteAllText(Path.Combine(bootRoot, "boot.ini"), ini.Replace("\r\n", "\n").Replace("\r", "\n"), new UTF8Encoding(false));
            File.WriteAllBytes(Path.Combine(bootRoot, "logo.bmp"), logo);
            File.WriteAllBytes(Path.Combine(bootRoot, dtbName), dtb);
        }

        internal static bool HasBmpDimensions(byte[] candidate, byte[] reference)
        {
            if (candidate.Length < 54 || reference.Length < 54 || candidate[0] != (byte)'B' || candidate[1] != (byte)'M' ||
                reference[0] != (byte)'B' || reference[1] != (byte)'M') return false;
            return BitConverter.ToInt32(candidate, 18) == BitConverter.ToInt32(reference, 18) &&
                   BitConverter.ToInt32(candidate, 22) == BitConverter.ToInt32(reference, 22) &&
                   BitConverter.ToInt16(candidate, 28) == BitConverter.ToInt16(reference, 28);
        }

        private static void WriteBackup(string root, string name, byte[] bytes)
        {
            string path = Path.Combine(root, name);
            string backup = path + ".bak";
            if (File.Exists(path) && !File.Exists(backup)) File.Copy(path, backup);
            if (bytes == null || bytes.Length == 0) throw new InvalidDataException("Archivo BOOT vacío: " + name);
        }

        private static void InstallMadoraBootstrap(string bootRoot, string bundle)
        {
            string payload = Path.Combine(bootRoot, "madora");
            string assetsSource = Path.Combine(bundle, "assets");
            string binarySource = Path.Combine(bundle, "madora-ui");
            if (!File.Exists(binarySource) || !Directory.Exists(assetsSource)) throw new InvalidDataException("No se pudo preparar el paquete ARM64 de Madora.");
            if (Directory.Exists(payload)) Directory.Delete(payload, true);
            Directory.CreateDirectory(Path.Combine(payload, "assets"));
            File.Copy(binarySource, Path.Combine(payload, "madora-ui"));
            CopyDirectory(assetsSource, Path.Combine(payload, "assets"));
            string activation = Path.Combine(bundle, "Activar Madora UI.sh");
            if (!File.Exists(activation)) throw new FileNotFoundException("No se encontró el activador de Madora.", activation);
            File.Copy(activation, Path.Combine(payload, "Activar Madora UI.sh"));
            File.WriteAllText(Path.Combine(payload, "version.txt"), "Madora Doggy\n", new UTF8Encoding(false));
        }

        public static void PatchFirstBoot(string bootRoot, Action<string> log)
        {
            string path = Path.Combine(bootRoot, "expandtoexfat.sh");
            if (!File.Exists(path)) return;
            string script = File.ReadAllText(path, Encoding.UTF8);
            if (script.Contains("MADORA_FIRSTBOOT_BACKUP=") && script.Contains("MADORA: restaurar la UI") && script.Contains("Activando Madora como interfaz principal"))
            {
                log("El primer arranque ya conserva y activa Madora; no se duplicaron los cambios.");
                return;
            }
            const string startMarker = "# ==================== Step 1: 卸载 roms ====================";
            const string mountMarker = "# ==================== Step 7: 配置 fstab ====================";
            const string cloneCall = "/boot/clone.sh 2>&1 | tee -a \"$LOG_FILE\" || log \"clone.sh exited with error (ignored)\"";
            if (!script.Contains(startMarker) || !script.Contains(mountMarker) || !script.Contains(cloneCall))
                throw new InvalidDataException("La versión del primer arranque no coincide con la base ArkOS4Clone esperada; se dejó sin cambiar para evitar romper el arranque.");

            string backup = "\n# MADORA: preservar el perfil antes de recrear EASYROMS.\nMADORA_FIRSTBOOT_BACKUP=/var/lib/madora-firstboot-preserve\nif mountpoint -q /roms && [ -d /roms/madora ]; then\n  sudo mkdir -p \"$MADORA_FIRSTBOOT_BACKUP\"\n  sudo cp -a /roms/madora/. \"$MADORA_FIRSTBOOT_BACKUP/\"\n  sudo sync\n  log \"Preservado el perfil de Madora antes de reformatear EASYROMS\"\nfi\n\n";
            script = script.Replace(startMarker, backup + startMarker);

            string restore = "# MADORA: restaurar la UI después de recrear EASYROMS.\nif mountpoint -q /roms && [ -d /var/lib/madora-firstboot-preserve ]; then\n  sudo mkdir -p /roms/madora\n  sudo cp -a /var/lib/madora-firstboot-preserve/. /roms/madora/\n  log \"Restaurados los archivos de Madora en EASYROMS\"\nfi\nif mountpoint -q /roms && [ -d /boot/madora ]; then\n  sudo mkdir -p /roms/madora /roms/tools\n  sudo cp -a /boot/madora/. /roms/madora/\n  sudo cp /boot/madora/\"Activar Madora UI.sh\" \"/roms/tools/Activar Madora UI.sh\"\n  sudo chmod +x \"/roms/tools/Activar Madora UI.sh\"\n  log \"Instalados Madora y su activador tras el primer montaje de EASYROMS\"\nfi\n";
            script = script.Replace(mountMarker, restore + mountMarker);

            string activationMarker = "  " + cloneCall + "\n";
            string activation = activationMarker + "  if [ -x \"/roms/tools/Activar Madora UI.sh\" ]; then\n    log \"Activando Madora como interfaz principal\"\n    \"/roms/tools/Activar Madora UI.sh\" || log \"La activación automática de Madora falló; el instalador queda disponible en EASYROMS/tools\"\n  fi\n";
            script = script.Replace(activationMarker, activation);
            File.WriteAllText(path, script.Replace("\r\n", "\n").Replace("\r", "\n"), new UTF8Encoding(false));
            log("Primer arranque parcheado para preservar Madora mientras EASYROMS se expande.");
        }

        public static List<InstallDisk> GetAvailableDisks()
        {
            var result = new List<InstallDisk>();
            int systemDisk = GetSystemDiskIndex();
            using (var searcher = new ManagementObjectSearcher("SELECT Index, Model, Size, InterfaceType, MediaType, PNPDeviceID FROM Win32_DiskDrive"))
            using (var disks = searcher.Get())
            {
                foreach (ManagementObject item in disks)
                {
                    int index = Convert.ToInt32(item["Index"] ?? -1);
                    string model = Convert.ToString(item["Model"] ?? "SD").Trim();
                    string iface = Convert.ToString(item["InterfaceType"] ?? "").Trim();
                    string media = Convert.ToString(item["MediaType"] ?? "");
                    string pnp = Convert.ToString(item["PNPDeviceID"] ?? "");
                    long size; try { size = Convert.ToInt64(item["Size"]); } catch { continue; }
                    bool removable = iface.Equals("USB", StringComparison.OrdinalIgnoreCase) ||
                                     media.IndexOf("removable", StringComparison.OrdinalIgnoreCase) >= 0 ||
                                     pnp.IndexOf("USB", StringComparison.OrdinalIgnoreCase) >= 0;
                    if (!removable || index < 0 || index == systemDisk || size < 4L * 1024 * 1024 * 1024) continue;
                    result.Add(new InstallDisk { Index = index, Size = size, Model = model, Interface = string.IsNullOrEmpty(iface) ? "lector SD" : iface, DeviceId = pnp });
                }
            }
            return result.OrderBy(x => x.Index).ToList();
        }

        private static int GetSystemDiskIndex()
        {
            string systemDrive = (Environment.GetEnvironmentVariable("SystemDrive") ?? "C:").TrimEnd('\\');
            try
            {
                using (var searcher = new ManagementObjectSearcher("ASSOCIATORS OF {Win32_LogicalDisk.DeviceID='" + systemDrive.Replace("'", "") + "'} WHERE AssocClass=Win32_LogicalDiskToPartition"))
                using (var partitions = searcher.Get())
                    foreach (ManagementObject partition in partitions)
                    {
                        Match match = System.Text.RegularExpressions.Regex.Match(Convert.ToString(partition["DeviceID"] ?? ""), @"Disk #(\d+)");
                        if (match.Success) return int.Parse(match.Groups[1].Value);
                    }
            }
            catch { }
            return -1;
        }

        private static string AssignBootLetter(int disk)
        {
            var used = new HashSet<char>(DriveInfo.GetDrives().Select(x => char.ToUpperInvariant(x.Name[0])));
            char letter = 'Z';
            while (letter >= 'D' && used.Contains(letter)) letter--;
            if (letter < 'D') throw new IOException("No hay una letra de unidad libre para aplicar el perfil BOOT.");
            RunDiskPart("select disk " + disk + Environment.NewLine + "select partition 1" + Environment.NewLine + "assign letter=" + letter);
            string root = letter + @":\";
            for (int i = 0; i < 30 && !File.Exists(Path.Combine(root, "expandtoexfat.sh")); i++) System.Threading.Thread.Sleep(500);
            if (!File.Exists(Path.Combine(root, "expandtoexfat.sh"))) throw new IOException("Windows no montó la partición BOOT después de grabar la SD.");
            return letter.ToString();
        }

        private static void RemoveBootLetter(int disk, string letter)
        {
            try { RunDiskPart("select disk " + disk + Environment.NewLine + "select partition 1" + Environment.NewLine + "remove letter=" + letter); }
            catch { }
        }

        private static void RunDiskPart(string commands)
        {
            string path = Path.Combine(Path.GetTempPath(), "madora-diskpart-" + Guid.NewGuid().ToString("N") + ".txt");
            try
            {
                File.WriteAllText(path, commands + Environment.NewLine + "exit" + Environment.NewLine, Encoding.ASCII);
                var start = new ProcessStartInfo("diskpart.exe", "/s \"" + path + "\"") { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true };
                using (var process = Process.Start(start))
                {
                    string output = process.StandardOutput.ReadToEnd();
                    string error = process.StandardError.ReadToEnd();
                    process.WaitForExit();
                    string combined = output + Environment.NewLine + error;
                    if (process.ExitCode != 0 || Regex.IsMatch(combined, @"DiskPart.*(error|err(or)?|fall[oó]|denegad)|error.*DiskPart", RegexOptions.IgnoreCase))
                        throw new IOException("No se pudo preparar la SD con DiskPart. " + (string.IsNullOrWhiteSpace(error) ? output : error));
                }
            }
            finally { if (File.Exists(path)) File.Delete(path); }
        }

        private static void WaitForFile(string path)
        {
            for (int i = 0; i < 30 && !File.Exists(path); i++) System.Threading.Thread.Sleep(500);
            if (!File.Exists(path)) throw new IOException("La partición BOOT no se montó después de escribir la imagen.");
        }

        private static void CopyDirectory(string source, string destination)
        {
            Directory.CreateDirectory(destination);
            foreach (string file in Directory.GetFiles(source)) File.Copy(file, Path.Combine(destination, Path.GetFileName(file)), true);
            foreach (string directory in Directory.GetDirectories(source)) CopyDirectory(directory, Path.Combine(destination, Path.GetFileName(directory)));
        }

        private static void CopyStream(Stream input, Stream output, Action<long, long> progress)
        {
            byte[] buffer = new byte[4 * 1024 * 1024]; long total = 0;
            while (true)
            {
                int count = input.Read(buffer, 0, buffer.Length);
                if (count <= 0) break;
                output.Write(buffer, 0, count); total += count;
                if (progress != null) progress(total, input.CanSeek ? input.Length : 0);
            }
        }

        private static void CopyExactly(Stream input, Stream output, long length)
        {
            byte[] buffer = new byte[4 * 1024 * 1024]; long remaining = length;
            while (remaining > 0)
            {
                int count = input.Read(buffer, 0, (int)Math.Min(buffer.Length, remaining));
                if (count <= 0) throw new EndOfStreamException("La partición BOOT termina antes de lo esperado.");
                output.Write(buffer, 0, count); remaining -= count;
            }
        }

        private static List<Partition> ReadPartitions(string path)
        {
            var list = new List<Partition>();
            using (var stream = File.OpenRead(path))
            using (var reader = new BinaryReader(stream))
            {
                stream.Position = 510;
                if (reader.ReadByte() != 0x55 || reader.ReadByte() != 0xAA) throw new InvalidDataException("La imagen no tiene una tabla MBR válida.");
                stream.Position = 446;
                for (int i = 0; i < 4; i++)
                {
                    reader.ReadBytes(4); byte type = reader.ReadByte(); reader.ReadBytes(3);
                    uint start = reader.ReadUInt32(); uint sectors = reader.ReadUInt32();
                    if (type != 0 && sectors != 0) list.Add(new Partition { Type = type, Offset = (long)start * 512, Length = (long)sectors * 512 });
                }
            }
            return list;
        }

        private sealed class Partition { public byte Type; public long Offset; public long Length; }

        public void Dispose()
        {
            bootFat?.Dispose();
            try { if (Directory.Exists(workDir)) Directory.Delete(workDir, true); } catch { }
        }

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern Microsoft.Win32.SafeHandles.SafeFileHandle CreateFile(string name, uint access, uint share, IntPtr security, uint creation, uint flags, IntPtr template);

        private sealed class Fat32Reader : IDisposable
        {
            private readonly FileStream stream;
            private readonly BinaryReader reader;
            private readonly int bytesPerSector, sectorsPerCluster, reserved, fatCount;
            private readonly long fatSizeSectors, dataOffset;
            private readonly uint rootCluster;
            private readonly long clusterSize;

            public Fat32Reader(string path)
            {
                stream = File.OpenRead(path); reader = new BinaryReader(stream, Encoding.UTF8, true);
                stream.Position = 11; bytesPerSector = reader.ReadUInt16(); sectorsPerCluster = reader.ReadByte(); reserved = reader.ReadUInt16(); fatCount = reader.ReadByte();
                stream.Position = 36; fatSizeSectors = reader.ReadUInt32();
                stream.Position = 44; rootCluster = reader.ReadUInt32();
                if (bytesPerSector < 512 || sectorsPerCluster == 0 || fatSizeSectors == 0) throw new InvalidDataException("BOOT no contiene un FAT32 legible.");
                clusterSize = (long)bytesPerSector * sectorsPerCluster;
                dataOffset = ((long)reserved + (long)fatCount * fatSizeSectors) * bytesPerSector;
            }

            public bool Exists(string path) { try { Find(path); return true; } catch (FileNotFoundException) { return false; } }
            public byte[] ReadAllBytes(string path)
            {
                var item = Find(path); if (item.Directory) throw new InvalidDataException("Se esperaba un archivo: " + path);
                if (item.Size > int.MaxValue) throw new InvalidDataException("Archivo BOOT demasiado grande: " + path);
                using (var output = new MemoryStream((int)item.Size)) { CopyFile(item, output); return output.ToArray(); }
            }
            public string ReadText(string path) => Encoding.UTF8.GetString(ReadAllBytes(path)).TrimEnd('\0');
            public IReadOnlyList<BootProfile> FindProfiles()
            {
                var profiles = new List<BootProfile>();
                FatItem consoles;
                try { consoles = Find("consoles"); } catch { return profiles; }
                foreach (var item in ReadDirectory(consoles.Cluster))
                {
                    if (!item.Directory || item.Name == "." || item.Name == "..") continue;
                    try
                    {
                        string iniPath = "consoles/" + item.Name + "/boot.ini";
                        string ini = ReadText(iniPath);
                        Match m = System.Text.RegularExpressions.Regex.Match(ini, @"[A-Za-z0-9_.-]+\.dtb", System.Text.RegularExpressions.RegexOptions.IgnoreCase);
                        if (!m.Success) continue;
                        string dtb = Path.GetFileName(m.Value);
                        if (!Exists("consoles/" + item.Name + "/" + dtb)) continue;
                        profiles.Add(new BootProfile { Name = item.Name.Replace('_', ' '), Directory = "consoles/" + item.Name, BootIni = iniPath, Dtb = dtb });
                    }
                    catch { }
                }
                return profiles.OrderBy(x => x.Name, StringComparer.CurrentCultureIgnoreCase).ToList();
            }
            private FatItem Find(string path)
            {
                uint parent = rootCluster; FatItem match = null;
                foreach (string segment in path.Replace('\\', '/').Split(new[] {'/'}, StringSplitOptions.RemoveEmptyEntries))
                {
                    match = ReadDirectory(parent).FirstOrDefault(x => string.Equals(x.Name, segment, StringComparison.OrdinalIgnoreCase));
                    if (match == null) throw new FileNotFoundException("Archivo no encontrado en BOOT: " + path);
                    if (segment != path.Split('/').Last() && !match.Directory) throw new FileNotFoundException("Ruta BOOT no encontrada: " + path);
                    parent = match.Cluster;
                }
                return match;
            }
            private List<FatItem> ReadDirectory(uint startCluster)
            {
                var output = new List<FatItem>(); var chain = GetChain(startCluster); var lfn = new SortedDictionary<int, string>();
                foreach (uint cluster in chain)
                {
                    stream.Position = ClusterOffset(cluster);
                    for (long pos = 0; pos < clusterSize; pos += 32)
                    {
                        byte[] e = reader.ReadBytes(32); if (e.Length < 32 || e[0] == 0x00) return output;
                        if (e[0] == 0xE5) { lfn.Clear(); continue; }
                        if (e[11] == 0x0F)
                        {
                            int seq = e[0] & 0x1F; var chars = new List<char>();
                            foreach (int offset in new[] { 1,3,5,7,9,14,16,18,20,22,24,28,30 })
                            { ushort c = BitConverter.ToUInt16(e, offset); if (c == 0 || c == 0xFFFF) continue; chars.Add((char)c); }
                            lfn[seq] = new string(chars.ToArray()); continue;
                        }
                        byte attr = e[11]; if ((attr & 0x08) != 0) { lfn.Clear(); continue; }
                        uint high = BitConverter.ToUInt16(e, 20), low = BitConverter.ToUInt16(e, 26);
                        string name;
                        if (lfn.Count > 0) name = string.Concat(lfn.OrderBy(x => x.Key).Select(x => x.Value));
                        else
                        {
                            string a = Encoding.ASCII.GetString(e, 0, 8).Trim(); string b = Encoding.ASCII.GetString(e, 8, 3).Trim();
                            name = b.Length == 0 ? a : a + "." + b;
                        }
                        lfn.Clear(); output.Add(new FatItem { Name = name, Cluster = (high << 16) | low, Directory = (attr & 0x10) != 0, Size = BitConverter.ToUInt32(e, 28) });
                    }
                }
                return output;
            }
            private void CopyFile(FatItem item, Stream destination)
            {
                long remaining = item.Size;
                foreach (uint cluster in GetChain(item.Cluster))
                {
                    if (remaining <= 0) break; stream.Position = ClusterOffset(cluster); long count = Math.Min(clusterSize, remaining);
                    byte[] buffer = new byte[64 * 1024]; while (count > 0) { int n = stream.Read(buffer, 0, (int)Math.Min(buffer.Length, count)); if (n <= 0) throw new EndOfStreamException(); destination.Write(buffer, 0, n); count -= n; remaining -= n; }
                }
                if (remaining != 0) throw new EndOfStreamException("Cadena FAT incompleta: " + item.Name);
            }
            private List<uint> GetChain(uint first)
            {
                var result = new List<uint>(); if (first < 2) return result; uint cluster = first; var seen = new HashSet<uint>();
                while (cluster >= 2 && cluster < 0x0FFFFFF8 && seen.Add(cluster))
                {
                    result.Add(cluster); stream.Position = (long)reserved * bytesPerSector + (long)cluster * 4;
                    cluster = reader.ReadUInt32() & 0x0FFFFFFF;
                    if (result.Count > 1000000) throw new InvalidDataException("Cadena FAT inválida.");
                }
                return result;
            }
            private long ClusterOffset(uint cluster) => dataOffset + ((long)cluster - 2) * clusterSize;
            public void Dispose() { reader.Dispose(); stream.Dispose(); }
            private sealed class FatItem { public string Name; public uint Cluster; public bool Directory; public uint Size; }
        }
    }
}
