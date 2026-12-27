using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.Linq;
using System.Net.Http;
using System.Net.Http.Headers;
using System.Net.Http.Json;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Text.Json;

namespace MadoraInstaller;

public class MyMadoraForm : Form
{
    readonly HttpClient client = new() { Timeout = TimeSpan.FromSeconds(8) };
    readonly TextBox host = new() { Text = "192.168.1. ", Width = 155 };
    readonly TextBox pin = new() { Width = 85, MaxLength = 6 };
    readonly Label status = new() { AutoSize = true, Text = "Activa myMadora en Ajustes → Red de la consola." };
    readonly DataGridView grid = new() { Dock = DockStyle.Fill, ReadOnly = true, AllowUserToAddRows = false, SelectionMode = DataGridViewSelectionMode.FullRowSelect, AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode.Fill, BackgroundColor = Color.White, RowHeadersVisible = false };
    readonly Label heading = new() { AutoSize = true, Font = new Font("Segoe UI", 17, FontStyle.Bold), Text = "Biblioteca de la consola" };
    string address, token;
    record Game(string Id, string Title, string System, int Launches, bool Blocked);
    record Snapshot(int? Battery, List<Game> Games);
    record Pair(string Token);
    static readonly JsonSerializerOptions json = new() { PropertyNameCaseInsensitive = true };

    public MyMadoraForm()
    {
        Text = "myMadora · Centro de gestión";
        Size = new Size(870, 610); MinimumSize = new Size(720, 500);
        StartPosition = FormStartPosition.CenterParent;
        BackColor = Color.FromArgb(244, 247, 252); Font = new Font("Segoe UI", 10);
        var tabs = new TabControl { Dock = DockStyle.Fill };
        var console = new TabPage("Consola por Wi-Fi");
        var appearance = new TabPage("Personalización");
        tabs.TabPages.AddRange(new[] { console, appearance }); Controls.Add(tabs);
        var top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 100, Padding = new Padding(12), WrapContents = true };
        var connect = new Button { Text = "Conectar", AutoSize = true };
        var refresh = new Button { Text = "Actualizar", AutoSize = true };
        var block = new Button { Text = "Bloquear / permitir juego", AutoSize = true };
        top.Controls.AddRange(new Control[] { new Label { Text = "IP", AutoSize = true }, host, new Label { Text = "PIN", AutoSize = true }, pin, connect, refresh, block, status });
        var title = new Panel { Dock = DockStyle.Top, Height = 52, Padding = new Padding(12) }; title.Controls.Add(heading);
        console.Controls.Add(grid); console.Controls.Add(top); console.Controls.Add(title);
        connect.Click += async (_, _) => await Connect();
        refresh.Click += async (_, _) => await RefreshGames();
        block.Click += async (_, _) => await ToggleBlock();
        var studio = new Button { Text = "Abrir editor de logo de arranque", AutoSize = true, Location = new Point(20, 88) };
        appearance.Controls.Add(new Label { Text = "Personaliza tu consola", Font = new Font("Segoe UI", 17, FontStyle.Bold), AutoSize = true, Location = new Point(20, 20) });
        appearance.Controls.Add(new Label { Text = "Crea un BMP de 640 × 480 y guárdalo en la ubicación de arranque de tu consola.", AutoSize = true, Location = new Point(20, 58) });
        appearance.Controls.Add(studio); studio.Click += (_, _) => new LogoStudioForm().ShowDialog(this);
    }
    async Task Connect()
    {
        try
        {
            token = null; grid.DataSource = null;
            if (!System.Net.IPAddress.TryParse(host.Text.Trim(), out var ip) || ip.AddressFamily != System.Net.Sockets.AddressFamily.InterNetwork) throw new Exception("Introduce la IPv4 de la consola.");
            address = "http://" + ip + ":8765";
            using var response = await client.PostAsJsonAsync(address + "/pair", new { pin = pin.Text.Trim() });
            response.EnsureSuccessStatusCode();
            token = (await response.Content.ReadFromJsonAsync<Pair>(json))?.Token;
            if (string.IsNullOrEmpty(token)) throw new Exception("La consola no devolvió una sesión.");
            await RefreshGames();
        }
        catch (Exception ex) { status.Text = "No se pudo conectar. Revisa IP, PIN y Wi-Fi. " + ex.Message; }
    }
    async Task RefreshGames()
    {
        try
        {
            if (string.IsNullOrEmpty(token)) { status.Text = "Conecta primero la consola."; return; }
            using var req = new HttpRequestMessage(HttpMethod.Get, address + "/status");
            req.Headers.Authorization = new AuthenticationHeaderValue("Bearer", token);
            using var res = await client.SendAsync(req); res.EnsureSuccessStatusCode();
            var data = await res.Content.ReadFromJsonAsync<Snapshot>(json);
            grid.DataSource = data.Games.OrderByDescending(g => g.Launches).Select(g => new { g.Id, Juego = g.Title, Sistema = g.System, Aperturas = g.Launches, Bloqueado = g.Blocked }).ToList();
            grid.Columns["Id"].Visible = false;
            status.Text = $"Conectado · Batería: {(data.Battery.HasValue ? data.Battery + "%" : "sin lectura")} · {data.Games.Count} juegos";
        }
        catch (Exception ex) { status.Text = "No se pudo actualizar: " + ex.Message; }
    }
    async Task ToggleBlock()
    {
        if (string.IsNullOrEmpty(token) || grid.SelectedRows.Count == 0) return;
        try
        {
            var row = grid.SelectedRows[0];
            string id = Convert.ToString(row.Cells["Id"].Value);
            bool blocked = Convert.ToBoolean(row.Cells["Bloqueado"].Value);
            using var req = new HttpRequestMessage(HttpMethod.Post, address + "/policy") { Content = JsonContent.Create(new { id, blocked = !blocked }) };
            req.Headers.Authorization = new AuthenticationHeaderValue("Bearer", token);
            using var res = await client.SendAsync(req); res.EnsureSuccessStatusCode();
            await RefreshGames();
        }
        catch (Exception ex) { status.Text = "No se pudo guardar: " + ex.Message; }
    }
    protected override void Dispose(bool disposing) { if (disposing) client.Dispose(); base.Dispose(disposing); }
}
