namespace Shared.Utils;
public static class Base32Decoder
{
    private const string Alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";

    public static byte[] Decode(string input)
    {
        input = input.TrimEnd('=').ToUpperInvariant();
        var bytes = new List<byte>();

        int buffer = 0;
        int bitsLeft = 0;

        foreach (char c in input)
        {
            int val = Alphabet.IndexOf(c);
            if (val < 0)
                throw new ArgumentException("Invalid Base32 character.");

            buffer <<= 5;
            buffer |= val & 31;
            bitsLeft += 5;

            if (bitsLeft >= 8)
            {
                bytes.Add((byte)(buffer >> bitsLeft - 8));
                bitsLeft -= 8;
            }
        }

        return bytes.ToArray();
    }
}
