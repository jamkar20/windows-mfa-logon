using QRCoder;
using System.Drawing;
using System.IO;
using System.Windows;
using System.Windows.Media.Imaging;

namespace Enrollment;

public partial class QrCodeDialog : Window
{
    public QrCodeDialog(string otpUri)
    {
        InitializeComponent();
        QrImage.Source = GenerateQrImage(otpUri);
    }

    private static BitmapImage GenerateQrImage(string content)
    {
        using var generator = new QRCodeGenerator();
        using var data = generator.CreateQrCode(
            content,
            QRCodeGenerator.ECCLevel.Q);

        using var qrCode = new QRCode(data);
        using Bitmap bitmap = qrCode.GetGraphic(20);

        using var ms = new MemoryStream();
        bitmap.Save(ms, System.Drawing.Imaging.ImageFormat.Png);
        ms.Position = 0;

        var image = new BitmapImage();
        image.BeginInit();
        image.CacheOption = BitmapCacheOption.OnLoad;
        image.StreamSource = ms;
        image.EndInit();

        return image;
    }

    private void Done_Click(object sender, RoutedEventArgs e)
    {
        DialogResult = true;
    }
}
