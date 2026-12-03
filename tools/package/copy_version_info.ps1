# D-527: the packaged launcher (BarAlice.exe) is Epic's BootstrapPackagedGame with only the icon replaced,
# so Explorer and Task Manager would call it "BootstrapPackagedGame". Copy the game exe's version resource
# (product name "Bar Alice", version) into the launcher.
param([Parameter(Mandatory)][string]$From, [Parameter(Mandatory)][string]$To)
$ErrorActionPreference = 'Stop'
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class VerRes {
  [DllImport("kernel32.dll", SetLastError=true, CharSet=CharSet.Unicode)] static extern IntPtr LoadLibraryEx(string f, IntPtr h, uint flags);
  [DllImport("kernel32.dll")] static extern bool FreeLibrary(IntPtr h);
  [DllImport("kernel32.dll", SetLastError=true)] static extern IntPtr FindResource(IntPtr h, IntPtr name, IntPtr type);
  [DllImport("kernel32.dll", SetLastError=true)] static extern IntPtr LoadResource(IntPtr h, IntPtr r);
  [DllImport("kernel32.dll")] static extern IntPtr LockResource(IntPtr r);
  [DllImport("kernel32.dll")] static extern uint SizeofResource(IntPtr h, IntPtr r);
  [DllImport("kernel32.dll", SetLastError=true, CharSet=CharSet.Unicode)] static extern IntPtr BeginUpdateResource(string f, bool del);
  [DllImport("kernel32.dll", SetLastError=true)] static extern bool UpdateResource(IntPtr u, IntPtr type, IntPtr name, ushort lang, byte[] data, uint size);
  [DllImport("kernel32.dll", SetLastError=true)] static extern bool EndUpdateResource(IntPtr u, bool discard);
  const uint LOAD_LIBRARY_AS_DATAFILE = 0x2; static readonly IntPtr RT_VERSION = (IntPtr)16, ID1 = (IntPtr)1;
  public static void Copy(string from, string to) {
    IntPtr m = LoadLibraryEx(from, IntPtr.Zero, LOAD_LIBRARY_AS_DATAFILE);
    if (m == IntPtr.Zero) throw new Exception("load " + from + " " + Marshal.GetLastWin32Error());
    byte[] data;
    try {
      IntPtr r = FindResource(m, ID1, RT_VERSION); if (r == IntPtr.Zero) throw new Exception("no version resource in " + from);
      uint n = SizeofResource(m, r); data = new byte[n]; Marshal.Copy(LockResource(LoadResource(m, r)), data, 0, (int)n);
    } finally { FreeLibrary(m); }
    IntPtr u = BeginUpdateResource(to, false); if (u == IntPtr.Zero) throw new Exception("open " + to + " " + Marshal.GetLastWin32Error());
    // The bootstrap's own version block is language 1033; replace it (same id/lang) so only one remains.
    if (!UpdateResource(u, RT_VERSION, ID1, 1033, data, (uint)data.Length)) { EndUpdateResource(u, true); throw new Exception("update " + Marshal.GetLastWin32Error()); }
    if (!EndUpdateResource(u, false)) throw new Exception("commit " + Marshal.GetLastWin32Error());
  }
}
'@
[VerRes]::Copy($From, $To)
$v = (Get-Item $To).VersionInfo
"[version] $To -> $($v.ProductName) / $($v.FileDescription) $($v.FileVersion)"
