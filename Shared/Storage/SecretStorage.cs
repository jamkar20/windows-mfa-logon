using Microsoft.Win32;

namespace Shared.Storage;

public static class SecretStorage
{
    private const string BasePath =
        @"SOFTWARE\WindowsMfaLogon\Users";

    public static void SaveUserSecret(
        string userSid,
        byte[] encryptedSecret)
    {


        using var key = Registry.LocalMachine.CreateSubKey(
            $@"{BasePath}\{userSid}",
            true);

        key.SetValue("Secret", encryptedSecret, RegistryValueKind.Binary);
        key.SetValue("Enabled", 1, RegistryValueKind.DWord);
        key.SetValue("EnrolledAt",
            DateTimeOffset.UtcNow.ToUnixTimeSeconds(),
            RegistryValueKind.QWord);
    }

    public static byte[]? LoadUserSecret(string userSid)
    {
        using var key = Registry.LocalMachine.OpenSubKey(
            $@"{BasePath}\{userSid}",
            false);

        if (key == null)
            return null;

        var encrypted = key.GetValue("Secret") as byte[];
        if (encrypted == null)
            return null;

        return encrypted;

    }
}
