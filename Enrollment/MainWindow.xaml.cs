using Enrollment;
using Shared.Models;
using Shared.OTP;
using Shared.Storage;
using Shared.Utils;
using System.Collections.ObjectModel;
using System.Security.Principal;
using System.Windows;

namespace EnrollmentApp;

public partial class MainWindow : Window
{
    private readonly ObservableCollection<User> _users =
        new();

    public MainWindow()
    {
        InitializeComponent();
        UsersGrid.ItemsSource = _users;
        LoadUsers();
    }

    private void LoadUsers()
    {
        _users.Clear();

        foreach (var user in UsersStorage.ListUsers())
            _users.Add(user);
    }

    // ================= Enroll =================

    private void Enroll_Click(object sender, RoutedEventArgs e)
    {
        var dialog = new SelectUserDialog();
        if (dialog.ShowDialog() != true)
            return;

        string username = dialog.SelectedUsername;
        string sid = ResolveSid(username);

        if (UsersStorage.UserExists(sid))
        {
            MessageBox.Show("User already enrolled.");
            return;
        }

        // 1. Generate Secret
        var base32 = OtpSecretGenerator.GenerateBase32Secret();
        var secretBytes = Base32Decoder.Decode(base32);

        // 2. Encrypt Secret (DPAPI)
        var encrypted = SecretProtector.Protect(secretBytes);

        // 3. Save
        UsersStorage.EnrollUser(
            userSid: sid,
            username: username,
            encryptedSecret: encrypted);

        string uri = OtpUriBuilder.BuildTotpUri(
            issuer: "WindowsMfaLogon",
            accountName: username,
            base32Secret: base32);

        var qrDialog = new QrCodeDialog(uri)
        {
            Owner = this
        };
        qrDialog.ShowDialog();

        LoadUsers();
    }

    // ================= Enable / Disable =================

    private void ToggleEnabled_Click(object sender, RoutedEventArgs e)
    {
        if (UsersGrid.SelectedItem is not User user)
            return;

        UsersStorage.SetUserEnabled(user.Sid, !user.Enabled);
        LoadUsers();
    }

    // ================= Unenroll =================

    private void Unenroll_Click(object sender, RoutedEventArgs e)
    {
        if (UsersGrid.SelectedItem is not User user)
            return;

        var confirm = MessageBox.Show(
            $"Remove MFA for {user.Username}?",
            "Confirm",
            MessageBoxButton.YesNo,
            MessageBoxImage.Warning);

        if (confirm != MessageBoxResult.Yes)
            return;

        UsersStorage.UnenrollUser(user.Sid);
        LoadUsers();
    }

    // ================= Helpers =================

    private static string ResolveSid(string username)
    {
        var account = new NTAccount(username);
        var sid = (SecurityIdentifier)
            account.Translate(typeof(SecurityIdentifier));
        return sid.Value;
    }
}
