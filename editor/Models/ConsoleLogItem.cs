namespace GameEngine.Editor.Models;

public sealed class ConsoleLogItem
{
    public string Timestamp { get; set; } = "";
    public string Message { get; set; } = "";
    public string Severity { get; set; } = "Info";
    public string IconText { get; set; } = "ℹ";
    public string ForegroundHex { get; set; } = "#DEDEDE";
    public string BadgeBgHex { get; set; } = "#1E293B";
}
