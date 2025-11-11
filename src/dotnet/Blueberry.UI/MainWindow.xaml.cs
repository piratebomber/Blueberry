using System;
using System.Collections.ObjectModel;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows;

namespace Blueberry.UI {
  public partial class MainWindow : Window {
    public record NsItem(string Id, string Name, string Root);

    ObservableCollection<NsItem> Items = new();

    string BaseDir => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Blueberry");

    public MainWindow() {
      InitializeComponent();
      NsList.ItemsSource = Items;
      RefreshList();
    }

    void RefreshList() {
      Items.Clear();
      var nsDir = Path.Combine(BaseDir, "ns");
      if (!Directory.Exists(nsDir)) return;
      foreach (var d in Directory.GetDirectories(nsDir)) {
        var id = Path.GetFileName(d);
        var name = id;
        var meta = Path.Combine(d, "ns.meta");
        if (File.Exists(meta)) {
          foreach (var line in File.ReadAllLines(meta)) {
            var idx = line.IndexOf('=');
            if (idx > 0) {
              var k = line.Substring(0, idx);
              var v = line.Substring(idx+1);
              if (k == "name") name = v;
            }
          }
        }
        Items.Add(new NsItem(id, name, d));
      }
    }

    string CliPath() => Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "..", "..", "..", "..", "out", "bin", "BlueberryCLI.exe");

    void OnRefresh(object sender, RoutedEventArgs e) => RefreshList();

    void OnCreate(object sender, RoutedEventArgs e) {
      var name = NameBox.Text?.Trim();
      var args = new StringBuilder("create");
      if (!string.IsNullOrEmpty(name)) args.Append($" --name \"{name}\"");
      RunCli(args.ToString());
      RefreshList();
    }

    NsItem? Selected() => NsList.SelectedItem as NsItem;

    void OnShell(object sender, RoutedEventArgs e) {
      var sel = Selected(); if (sel == null) return;
      RunCli($"shell --ns {sel.Id}");
    }

    void OnDelete(object sender, RoutedEventArgs e) {
      var sel = Selected(); if (sel == null) return;
      if (MessageBox.Show($"Delete {sel.Id}?", "Confirm", MessageBoxButton.YesNo) == MessageBoxResult.Yes) {
        RunCli($"delete --ns {sel.Id}");
        RefreshList();
      }
    }

    void RunCli(string args) {
      var psi = new ProcessStartInfo(CliPath(), args) { UseShellExecute = true };
      Process.Start(psi);
    }
  }
}
