// Runs Metapad X on a desktop of its own, which is never shown, so that a script can start and
// drive it without a window on the screen and without taking the keyboard or the mouse.
// devtools/speed.ps1 loads it with Add-Type.
//
// Each program runs in a job that ends it when the job is closed, so that a script that stops
// leaves nothing running. Window messages (SendMessage, PostMessage) reach the desktop's windows
// from the script; SendInput, UI Automation, and screenshots don't.

using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Text;

public sealed class HiddenDesktop : IDisposable
{
	const uint GenericAll = 0x10000000;

	public readonly string Name;
	internal IntPtr Handle;

	public HiddenDesktop()
	{
		Name = "MetapadX.Hidden." + Process.GetCurrentProcess().Id + "." + Environment.TickCount;
		Handle = CreateDesktopW(Name, IntPtr.Zero, IntPtr.Zero, 0, GenericAll, IntPtr.Zero);
		if (Handle == IntPtr.Zero)
			throw new Win32Exception();
	}

	/// <summary>Starts a program on the desktop, in a folder, with a command line after its name.</summary>
	public HiddenProcess Start(string program, string arguments, string folder)
	{
		return new HiddenProcess(this, program, arguments, folder);
	}

	public void Dispose()
	{
		if (Handle != IntPtr.Zero) { CloseDesktop(Handle); Handle = IntPtr.Zero; }
	}

	[DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)] static extern IntPtr CreateDesktopW(string name, IntPtr device, IntPtr mode, uint flags, uint access, IntPtr attributes);
	[DllImport("user32.dll", SetLastError = true)] static extern bool CloseDesktop(IntPtr desktop);
}

public sealed class HiddenProcess : IDisposable
{
	const uint CreateSuspended = 0x4, KillOnJobClose = 0x2000, WaitTimeout = 0x102;
	const int ExtendedLimitInformation = 9;

	readonly HiddenDesktop desktop;
	readonly Stopwatch clock;
	IntPtr job, process, thread;
	public readonly int ProcessId;

	internal HiddenProcess(HiddenDesktop desktop, string program, string arguments, string folder)
	{
		this.desktop = desktop;
		job = CreateJobObjectW(IntPtr.Zero, null);
		if (job == IntPtr.Zero)
			throw new Win32Exception();
		JobLimits limits = new JobLimits { LimitFlags = KillOnJobClose };
		Check(SetInformationJobObject(job, ExtendedLimitInformation, ref limits, Marshal.SizeOf(typeof(JobLimits))));
		StartupInfo startup = new StartupInfo { Size = Marshal.SizeOf(typeof(StartupInfo)), Desktop = desktop.Name };
		StringBuilder commandLine = new StringBuilder("\"" + program + "\"" + (string.IsNullOrEmpty(arguments) ? "" : " " + arguments));
		ProcessInfo started;
		clock = Stopwatch.StartNew();
		Check(CreateProcessW(program, commandLine, IntPtr.Zero, IntPtr.Zero, false, CreateSuspended, IntPtr.Zero, folder, ref startup, out started));
		process = started.Process;
		thread = started.Thread;
		ProcessId = started.ProcessId;
		Check(AssignProcessToJobObject(job, process));
		if (ResumeThread(thread) == uint.MaxValue)
			throw new Win32Exception();
	}

	/// <summary>
	/// Waits until the program has started and is waiting for input (WaitForInputIdle): for
	/// Metapad X, once the file on its command line has loaded. Returns the milliseconds since the
	/// process was created, or -1 if it didn't get there in time or ended.
	/// </summary>
	public double WaitUntilReady(int milliseconds)
	{
		uint result = WaitForInputIdle(process, (uint)milliseconds);
		double elapsed = clock.Elapsed.TotalMilliseconds;
		return result == 0 && !HasExited ? elapsed : -1;
	}

	public bool HasExited { get { return WaitForSingleObject(process, 0) == 0; } }

	/// <summary>The most memory the process has had in RAM at once (its peak working set), in bytes.</summary>
	public long PeakWorkingSet()
	{
		MemoryCounters counters = new MemoryCounters { Size = Marshal.SizeOf(typeof(MemoryCounters)) };
		return K32GetProcessMemoryInfo(process, ref counters, counters.Size) ? (long)counters.PeakWorkingSetSize : -1;
	}

	/// <summary>The program's visible top-level windows.</summary>
	public List<IntPtr> Windows()
	{
		List<IntPtr> found = new List<IntPtr>();
		EnumDesktopWindows(desktop.Handle, (h, l) => {
			uint pid;
			GetWindowThreadProcessId(h, out pid);
			if (pid == (uint)ProcessId && IsWindowVisible(h))
				found.Add(h);
			return true;
		}, IntPtr.Zero);
		return found;
	}

	/// <summary>The program's top-level window of a class, waiting for it up to a time; zero if none came.</summary>
	public IntPtr WaitForWindow(string className, int milliseconds)
	{
		for (int waited = 0; waited <= milliseconds; waited += 50) {
			foreach (IntPtr h in Windows())
				if (ClassOf(h) == className)
					return h;
			System.Threading.Thread.Sleep(50);
		}
		return IntPtr.Zero;
	}

	/// <summary>The first child window of a class, at any depth; zero if there is none.</summary>
	public static IntPtr FindChild(IntPtr parent, string className)
	{
		IntPtr found = IntPtr.Zero;
		EnumChildWindows(parent, (c, l) => {
			if (ClassOf(c) != className)
				return true;
			found = c;
			return false;
		}, IntPtr.Zero);
		return found;
	}

	public static string ClassOf(IntPtr h)
	{
		StringBuilder c = new StringBuilder(256);
		GetClassNameW(h, c, c.Capacity);
		return c.ToString();
	}

	/// <summary>
	/// Sends a message that writes text to a buffer it is given, such as a status bar's SB_GETTEXT,
	/// with a buffer in the program's own memory (only WM_GETTEXT and a few others are copied
	/// between processes), and returns the text.
	/// </summary>
	public string GetText(IntPtr window, int message, IntPtr wParam, int maxChars)
	{
		const uint Commit = 0x1000, Reserve = 0x2000, Release = 0x8000, ReadWrite = 0x04;
		int bytes = (maxChars + 1) * 2;
		IntPtr remote = VirtualAllocEx(process, IntPtr.Zero, (UIntPtr)bytes, Commit | Reserve, ReadWrite);
		if (remote == IntPtr.Zero)
			throw new Win32Exception();
		try {
			SendMessageW(window, message, wParam, remote);
			byte[] buffer = new byte[bytes];
			UIntPtr read;
			Check(ReadProcessMemory(process, remote, buffer, (UIntPtr)bytes, out read));
			string text = Encoding.Unicode.GetString(buffer);
			int end = text.IndexOf('\0');
			return end < 0 ? text : text.Substring(0, end);
		} finally {
			VirtualFreeEx(process, remote, UIntPtr.Zero, Release);
		}
	}

	/// <summary>The text of a part of a status bar (SB_GETTEXT).</summary>
	public string StatusText(IntPtr statusBar, int part)
	{
		return GetText(statusBar, 0x40D, (IntPtr)part, 1024);	//SB_GETTEXTW
	}

	/// <summary>Whether the program ended within the time.</summary>
	public bool WaitForExit(int milliseconds)
	{
		return WaitForSingleObject(process, (uint)milliseconds) == 0;
	}

	/// <summary>Ends the program, if it is still running.</summary>
	public void Dispose()
	{
		if (job != IntPtr.Zero) { TerminateJobObject(job, 1); CloseHandle(job); job = IntPtr.Zero; }
		if (thread != IntPtr.Zero) { CloseHandle(thread); thread = IntPtr.Zero; }
		if (process != IntPtr.Zero) { CloseHandle(process); process = IntPtr.Zero; }
	}

	static void Check(bool done) { if (!done) throw new Win32Exception(); }

	[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
	struct StartupInfo
	{
		public int Size; public string Reserved; public string Desktop; public string Title;
		public int X, Y, Width, Height, CharacterWidth, CharacterHeight, Fill, Flags;
		public short ShowWindow, ReservedSize;
		public IntPtr ReservedData, StandardInput, StandardOutput, StandardError;
	}

	[StructLayout(LayoutKind.Sequential)]
	struct ProcessInfo { public IntPtr Process, Thread; public int ProcessId, ThreadId; }

	[StructLayout(LayoutKind.Sequential)]
	struct JobLimits
	{
		public long ProcessUserTime, JobUserTime;
		public uint LimitFlags;
		public UIntPtr MinimumWorkingSet, MaximumWorkingSet;
		public uint ActiveProcesses;
		public UIntPtr Affinity;
		public uint PriorityClass, SchedulingClass;
		public ulong ReadOperationCount, WriteOperationCount, OtherOperationCount, ReadTransferCount, WriteTransferCount, OtherTransferCount;
		public UIntPtr ProcessMemoryLimit, JobMemoryLimit, PeakProcessMemoryUsed, PeakJobMemoryUsed;
	}

	[StructLayout(LayoutKind.Sequential)]
	struct MemoryCounters
	{
		public int Size;
		public uint PageFaultCount;
		public UIntPtr PeakWorkingSetSize, WorkingSetSize, QuotaPeakPagedPoolUsage, QuotaPagedPoolUsage;
		public UIntPtr QuotaPeakNonPagedPoolUsage, QuotaNonPagedPoolUsage, PagefileUsage, PeakPagefileUsage;
	}

	delegate bool EnumProc(IntPtr h, IntPtr l);
	[DllImport("user32.dll")] static extern bool EnumDesktopWindows(IntPtr desktop, EnumProc f, IntPtr l);
	[DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr parent, EnumProc f, IntPtr l);
	[DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
	[DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
	[DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
	[DllImport("user32.dll")] static extern uint WaitForInputIdle(IntPtr process, uint milliseconds);
	[DllImport("user32.dll")] static extern IntPtr SendMessageW(IntPtr h, int message, IntPtr wParam, IntPtr lParam);
	[DllImport("kernel32.dll", SetLastError = true)] static extern IntPtr VirtualAllocEx(IntPtr process, IntPtr address, UIntPtr size, uint type, uint protect);
	[DllImport("kernel32.dll")] static extern bool VirtualFreeEx(IntPtr process, IntPtr address, UIntPtr size, uint type);
	[DllImport("kernel32.dll", SetLastError = true)] static extern bool ReadProcessMemory(IntPtr process, IntPtr address, byte[] buffer, UIntPtr size, out UIntPtr read);
	[DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] static extern IntPtr CreateJobObjectW(IntPtr attributes, string name);
	[DllImport("kernel32.dll", SetLastError = true)] static extern bool SetInformationJobObject(IntPtr job, int kind, ref JobLimits info, int size);
	[DllImport("kernel32.dll", SetLastError = true)] static extern bool AssignProcessToJobObject(IntPtr job, IntPtr process);
	[DllImport("kernel32.dll", SetLastError = true)] static extern bool TerminateJobObject(IntPtr job, uint code);
	[DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] static extern bool CreateProcessW(string program, StringBuilder commandLine, IntPtr processAttributes, IntPtr threadAttributes, bool inherit, uint flags, IntPtr environment, string folder, ref StartupInfo startup, out ProcessInfo info);
	[DllImport("kernel32.dll", SetLastError = true)] static extern uint ResumeThread(IntPtr thread);
	[DllImport("kernel32.dll")] static extern uint WaitForSingleObject(IntPtr handle, uint milliseconds);
	[DllImport("kernel32.dll")] static extern bool K32GetProcessMemoryInfo(IntPtr process, ref MemoryCounters counters, int size);
	[DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);
}

/// <summary>Text that looks like a log file, the same for the same seed.</summary>
public static class SampleText
{
	static readonly string[] Words = {
		"request", "handled", "worker", "queue", "timeout", "retry", "cache", "miss", "hit", "user",
		"session", "opened", "closed", "file", "saved", "loaded", "error", "warning", "connection",
		"reset", "by", "peer", "the", "of", "and", "to", "in", "for", "with", "on", "at", "from",
		"caf\u00e9", "na\u00efve", "\u00fcber", "r\u00e9sum\u00e9", "\u2014", "\u00a9", "stra\u00dfe", "\u00bd",
	};
	static readonly string[] Levels = { "INFO ", "INFO ", "INFO ", "DEBUG", "WARN ", "ERROR" };

	/// <summary>About the given number of characters, in lines that end with newline.</summary>
	public static string Make(int characters, string newline, int seed)
	{
		Random random = new Random(seed);
		StringBuilder text = new StringBuilder(characters + 200);
		DateTime time = new DateTime(2026, 12, 17, 8, 0, 0);
		while (text.Length < characters) {
			time = time.AddMilliseconds(random.Next(1, 2000));
			text.Append(time.ToString("yyyy-MM-dd HH:mm:ss.fff")).Append(' ').Append(Levels[random.Next(Levels.Length)]);
			text.Append(" worker-").Append(random.Next(1, 9)).Append('\t');
			int words = random.Next(3, 18);
			for (int i = 0; i < words; i++)
				text.Append(i == 0 ? "" : " ").Append(Words[random.Next(Words.Length)]);
			text.Append(newline);
		}
		return text.ToString();
	}
}
