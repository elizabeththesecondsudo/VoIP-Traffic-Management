// UdpForwarder.cs   ––  C# 7.3‑compatible
using System;
using System.Net;
using System.Net.Sockets;
using System.Threading;
using System.Threading.Tasks;

internal static class UdpForwarder
{
    private const int ListenPortRtp = 12341;
    private const int SourcePortRtp = 53568;
    private const int DestPortRtp = 12346;

    private const int ListenPortRtcp = 12342;
    private const int SourcePortRtcp = 53569;
    private const int DestPortRtcp = 12347;

    private static async Task Main()
    {
        var cts = new CancellationTokenSource();
        Console.CancelKeyPress += (_, e) => { e.Cancel = true; cts.Cancel(); };

        Console.WriteLine("Forwarding UDP packets (Ctrl‑C to quit):");
        Console.WriteLine($"  RTP : {ListenPortRtp}  →  {DestPortRtp}   (source {SourcePortRtp})");
        Console.WriteLine($"  RTCP: {ListenPortRtcp} →  {DestPortRtcp}  (source {SourcePortRtcp})");

        await Task.WhenAll(
            ForwardAsync(ListenPortRtp, SourcePortRtp, DestPortRtp, cts.Token),
            ForwardAsync(ListenPortRtcp, SourcePortRtcp, DestPortRtcp, cts.Token));

        Console.WriteLine("Forwarder stopped.");
    }

    private static async Task ForwardAsync(int listenPort,
                                           int sourcePort,
                                           int destPort,
                                           CancellationToken ct)
    {
        // classic using‑STATEMENTS (C# 7.3)
        using (UdpClient inSock = new UdpClient(new IPEndPoint(IPAddress.Any, listenPort)))
        using (UdpClient outSock = new UdpClient(new IPEndPoint(IPAddress.Loopback, sourcePort)))
        {
            var dest = new IPEndPoint(IPAddress.Loopback, destPort);

            try
            {
                while (!ct.IsCancellationRequested)
                {
                    UdpReceiveResult r = await inSock.ReceiveAsync();
                    await outSock.SendAsync(r.Buffer, r.Buffer.Length, dest);

                    Console.WriteLine($"[{listenPort}] {r.Buffer.Length} bytes  →  {destPort}");
                }
            }
            catch (OperationCanceledException)
            {
                /* graceful Ctrl‑C */
            }
            catch (Exception ex)
            {
                Console.WriteLine($"[{listenPort}] Error: {ex.Message}");
            }
        }
    }
}
