using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Windows.Forms;

namespace MadoraInstaller;

public class LogoStudioForm : Form
{
    readonly PictureBox preview = new() { Size = new Size(480, 360), SizeMode = PictureBoxSizeMode.Zoom, BackColor = Color.Black };
    readonly TextBox caption = new() { Text = "powered by madora", Width = 210 };
    readonly TrackBar scale = new() { Minimum = 20, Maximum = 100, Value = 75, Width = 200 };
    Color background = Color.FromArgb(15, 20, 32);
    Image source;
    public LogoStudioForm()
    {
        Text = "myMadora · Editor de arranque"; ClientSize = new Size(760, 410);
        StartPosition = FormStartPosition.CenterParent; Font = new Font("Segoe UI", 10);
        preview.Location = new Point(16, 24); Controls.Add(preview);
        var tools = new FlowLayoutPanel { Location = new Point(510, 24), Size = new Size(240, 370), FlowDirection = FlowDirection.TopDown, WrapContents = false };
        Controls.Add(tools);
        Button AddButton(string title, Action action) { var b = new Button { Text = title, Width = 210, Height = 34 }; tools.Controls.Add(b); b.Click += (_, _) => action(); return b; }
        AddButton("Elegir imagen", () => {
            using var d = new OpenFileDialog { Filter = "Imágenes|*.png;*.jpg;*.jpeg;*.bmp" };
            if (d.ShowDialog(this) != DialogResult.OK) return;
            using var img = Image.FromFile(d.FileName); source?.Dispose(); source = new Bitmap(img); Render();
        });
        AddButton("Color de fondo", () => { using var d = new ColorDialog { Color = background }; if (d.ShowDialog(this) == DialogResult.OK) { background = d.Color; Render(); } });
        tools.Controls.Add(new Label { Text = "Tamaño de imagen", AutoSize = true }); tools.Controls.Add(scale);
        tools.Controls.Add(new Label { Text = "Texto inferior", AutoSize = true }); tools.Controls.Add(caption);
        scale.ValueChanged += (_, _) => Render(); caption.TextChanged += (_, _) => Render();
        AddButton("Guardar BMP 640 × 480", () => {
            using var d = new SaveFileDialog { Filter = "BMP de 24 bits|*.bmp", FileName = "logo.bmp" };
            if (d.ShowDialog(this) != DialogResult.OK) return;
            using var bmp = new Bitmap(640, 480, PixelFormat.Format24bppRgb);
            using (var g = Graphics.FromImage(bmp)) g.DrawImage(preview.Image, 0, 0, 640, 480);
            bmp.Save(d.FileName, ImageFormat.Bmp);
        });
        Render();
    }
    void Render()
    {
        var bmp = new Bitmap(640, 480, PixelFormat.Format24bppRgb);
        using (var g = Graphics.FromImage(bmp))
        {
            g.Clear(background); g.SmoothingMode = SmoothingMode.AntiAlias; g.InterpolationMode = InterpolationMode.HighQualityBicubic;
            if (source != null) {
                float factor = Math.Min(640f / source.Width, 360f / source.Height) * scale.Value / 100f;
                float w = source.Width * factor, h = source.Height * factor;
                g.DrawImage(source, (640-w)/2, (390-h)/2, w, h);
            } else {
                using var f = new Font("Segoe UI", 54, FontStyle.Bold); using var b = new SolidBrush(Color.White);
                var size = g.MeasureString("R36S", f); g.DrawString("R36S", f, b, (640-size.Width)/2, 110);
            }
            using var font = new Font("Segoe UI", 17); using var brush = new SolidBrush(Color.White);
            using var center = new StringFormat { Alignment = StringAlignment.Center };
            g.DrawString(caption.Text, font, brush, new RectangleF(16, 410, 608, 60), center);
        }
        var old = preview.Image; preview.Image = bmp; old?.Dispose();
    }
    protected override void Dispose(bool disposing) { if (disposing) { source?.Dispose(); preview.Image?.Dispose(); } base.Dispose(disposing); }
}
