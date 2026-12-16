// Minimal reader for read-only STFS packages (LIVE / PIRS), as used by Xbox Live Arcade games.
// Every block is checked against the package's own SHA-1 tables, so a damaged copy is reported.
using System;
using System.Collections.Generic;
using System.IO;
using System.Security.Cryptography;
using System.Text;

public static class Stfs
{
    const int Block = 0x1000, PerTable = 170;

    public static int Extract(string package, string destination)
    {
        using (var f = File.OpenRead(package))
        using (var sha = SHA1.Create())
        {
            var head = Read(f, 0, 0x400);
            var magic = Encoding.ASCII.GetString(head, 0, 4);
            if (magic != "LIVE" && magic != "PIRS") throw new Exception("Ce fichier n'est pas un paquet Xbox Live (LIVE/PIRS).");
            long headerSize = ((uint)(head[0x340] << 24 | head[0x341] << 16 | head[0x342] << 8 | head[0x343]) + 0xFFFL) & ~0xFFFL;
            if ((head[0x37B] & 1) == 0) throw new Exception("Format de paquet non pris en charge.");
            int tableBlocks = head[0x37C] | head[0x37D] << 8;
            int block = head[0x37E] | head[0x37F] << 8 | head[0x380] << 16;

            var names = new List<string>();
            var files = 0;
            var root = Path.GetFullPath(destination);
            for (int t = 0; t < tableBlocks; t++)
            {
                int next;
                var data = DataBlock(f, sha, headerSize, block, out next);
                for (int e = 0; e < Block; e += 0x40)
                {
                    int flags = data[e + 0x28], length = flags & 0x3F;
                    if (length == 0) continue;
                    var name = Encoding.ASCII.GetString(data, e, Math.Min(length, 0x28));
                    if (name.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0 || name == "..")
                        throw new Exception("Nom de fichier invalide dans le paquet.");
                    int parent = (short)(data[e + 0x32] << 8 | data[e + 0x33]);
                    var path = parent < 0 ? name : Path.Combine(names[parent], name);
                    names.Add(path);
                    var full = Path.Combine(root, path);
                    if ((flags & 0x80) != 0) { Directory.CreateDirectory(full); continue; }
                    int current = data[e + 0x2F] | data[e + 0x30] << 8 | data[e + 0x31] << 16;
                    long size = (uint)(data[e + 0x34] << 24 | data[e + 0x35] << 16 | data[e + 0x36] << 8 | data[e + 0x37]);
                    Directory.CreateDirectory(Path.GetDirectoryName(full));
                    using (var o = File.Create(full))
                    {
                        while (size > 0)
                        {
                            int following;
                            var chunk = DataBlock(f, sha, headerSize, current, out following);
                            int n = (int)Math.Min(size, Block);
                            o.Write(chunk, 0, n);
                            size -= n;
                            current = following;
                        }
                    }
                    files++;
                }
                block = next;
            }
            return files;
        }
    }

    static byte[] Read(FileStream f, long offset, int count)
    {
        var b = new byte[count];
        f.Position = offset;
        for (int got = 0; got < count; )
        {
            int n = f.Read(b, got, count - got);
            if (n <= 0) throw new Exception("Paquet tronqué.");
            got += n;
        }
        return b;
    }

    // Position, in 4 KiB blocks after the header, of data block n: one hash table precedes each group.
    static long DataIndex(long n)
    {
        long result = n, span = PerTable;
        for (int level = 0; level < 3; level++)
        {
            result += (n + span) / span;
            if (n < span) break;
            span *= PerTable;
        }
        return result;
    }

    static long TableIndex(long n)
    {
        long group = n / PerTable, index = group * (PerTable + 1);
        if (group == 0) return 0;
        index += n / (PerTable * PerTable) + 1;
        if (n / (PerTable * PerTable) > 0) index += 1;
        return index;
    }

    static byte[] DataBlock(FileStream f, SHA1 sha, long headerSize, int n, out int next)
    {
        var entry = Read(f, headerSize + TableIndex(n) * Block + (n % PerTable) * 0x18, 0x18);
        next = entry[0x15] << 16 | entry[0x16] << 8 | entry[0x17];
        var data = Read(f, headerSize + DataIndex(n) * Block, Block);
        var hash = sha.ComputeHash(data);
        for (int i = 0; i < 20; i++)
            if (hash[i] != entry[i]) throw new Exception("Paquet endommagé (bloc " + n + "). Refaites la copie depuis la console.");
        return data;
    }
}
