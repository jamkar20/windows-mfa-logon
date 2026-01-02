using Microsoft.Win32;
using Shared.Models;

namespace Shared.Storage;

public static class UsersStorage
{
    private const string BasePath =
        @"SOFTWARE\WindowsMfaLogon\Users";

    // ========= Public API (UI Friendly) =========

    public static IReadOnlyList<User> ListUsers()
    {
        var result = new List<User>();

        using var root = Registry.LocalMachine.OpenSubKey(BasePath, false);
        if (root == null)
            return result;

        foreach (var sid in root.GetSubKeyNames())
        {
            using var key = root.OpenSubKey(sid, false);
            if (key == null)
                continue;

            result.Add(ReadUser(key, sid));
        }

        return result;
    }

    public static void EnrollUser(
        string userSid,
        string username,
        byte[] encryptedSecret)
    {
        if (UserExists(userSid))
            throw new InvalidOperationException("User already enrolled.");

        using var key = Registry.LocalMachine.CreateSubKey(
            $@"{BasePath}\{userSid}", true);

        key.SetValue("Sid", userSid, RegistryValueKind.String);
        key.SetValue("Username", username, RegistryValueKind.String);
        key.SetValue("Enabled", 1, RegistryValueKind.DWord);
        key.SetValue("EnrolledAt",
            DateTimeOffset.UtcNow.ToUnixTimeSeconds(),
            RegistryValueKind.QWord);
        key.SetValue("Secret", encryptedSecret, RegistryValueKind.Binary);
    }

    public static void UnenrollUser(string userSid)
    {
        using var root = Registry.LocalMachine.OpenSubKey(BasePath, true);
        root?.DeleteSubKeyTree(userSid, false);
    }

    public static void SetUserEnabled(string userSid, bool enabled)
    {
        using var key = OpenUserKeyWritable(userSid);
        key.SetValue("Enabled",
            enabled ? 1 : 0,
            RegistryValueKind.DWord);
    }

    public static bool UserExists(string userSid)
    {
        using var key = Registry.LocalMachine.OpenSubKey(
            $@"{BasePath}\{userSid}", false);

        return key != null;
    }

    // ========= Internal Helpers =========

    private static RegistryKey OpenUserKeyWritable(string sid)
    {
        return Registry.LocalMachine.OpenSubKey(
            $@"{BasePath}\{sid}", true)
            ?? throw new InvalidOperationException("User not enrolled.");
    }

    private static User ReadUser(RegistryKey key, string sid)
    {
        var username = key.GetValue("Username") as string ?? "(unknown)";

        var enabled =
            Convert.ToInt32(key.GetValue("Enabled", 0)) == 1;

        var enrolledAtUnix =
            (long)(key.GetValue("EnrolledAt", 0L));

        return new User
        {
            Sid = sid,
            Username = username,
            Enabled = enabled,
            EnrolledAt = DateTimeOffset.FromUnixTimeSeconds(enrolledAtUnix).ToLocalTime()
        };
    }


    
}
