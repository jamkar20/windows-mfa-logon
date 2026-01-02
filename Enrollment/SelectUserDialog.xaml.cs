using System.Collections.ObjectModel;
using System.DirectoryServices.AccountManagement;
using System.Windows;

namespace EnrollmentApp;

public partial class SelectUserDialog : Window
{
    public string SelectedUsername { get; private set; } = string.Empty;

    public SelectUserDialog()
    {
        InitializeComponent();
        LoadUsers();
    }

    private void LoadUsers()
    {
        var users = new ObservableCollection<UserItem>();

        using var ctx = new PrincipalContext(ContextType.Machine);
        using var searcher = new PrincipalSearcher(new UserPrincipal(ctx));

        foreach (var result in searcher.FindAll())
        {
            if (result is UserPrincipal user &&
                !string.IsNullOrWhiteSpace(user.SamAccountName))
            {
                users.Add(new UserItem
                {
                    Username = user.SamAccountName,
                    DisplayName = $"{Environment.MachineName}\\{user.SamAccountName}"
                });
            }
        }

        UsersList.ItemsSource = users;
    }

    private void Select_Click(object sender, RoutedEventArgs e)
    {
        if (UsersList.SelectedItem is not UserItem user)
            return;

        SelectedUsername = user.DisplayName;
        DialogResult = true;
    }

    private void Cancel_Click(object sender, RoutedEventArgs e)
    {
        DialogResult = false;
    }

    private sealed class UserItem
    {
        public string Username { get; init; } = null!;
        public string DisplayName { get; init; } = null!;
    }
}
