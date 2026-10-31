using System.IO;
using System.IO.Pipes;
using System.Text;
using System.Text.Json;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Services;

public sealed class McpServerService : IDisposable
{
    private const string McpPipeName = "AetherGameEngineMcp";
    private readonly MainViewModel _viewModel;
    private bool _isDisposed;
    private NamedPipeServerStream? _pipeStream;

    public McpServerService(MainViewModel viewModel)
    {
        _viewModel = viewModel;
    }

    public void StartNamedPipeServer()
    {
        Task.Run(RunNamedPipeLoop);
    }

    public async Task RunStdioServerAsync()
    {
        using var streamReader = new StreamReader(Console.OpenStandardInput(), Encoding.UTF8);
        using var streamWriter = new StreamWriter(Console.OpenStandardOutput(), Encoding.UTF8) { AutoFlush = true };

        while (!_isDisposed)
        {
            string? inputLine = await streamReader.ReadLineAsync();
            if (inputLine == null) break;

            string responseJson = ProcessJsonRpcMessage(inputLine);
            if (!string.IsNullOrEmpty(responseJson))
            {
                await streamWriter.WriteLineAsync(responseJson);
            }
        }
    }

    private async Task RunNamedPipeLoop()
    {
        while (!_isDisposed)
        {
            try
            {
                _pipeStream = new NamedPipeServerStream(McpPipeName, PipeDirection.InOut, 1, PipeTransmissionMode.Byte, PipeOptions.Asynchronous);
                _viewModel.AddLog($"[MCP-SERVER] Listening on \\\\.\\pipe\\{McpPipeName}");
                await _pipeStream.WaitForConnectionAsync();

                using var pipeReader = new StreamReader(_pipeStream, Encoding.UTF8);
                using var pipeWriter = new StreamWriter(_pipeStream, Encoding.UTF8) { AutoFlush = true };

                _viewModel.AddLog("[MCP-SERVER] AI Agent connected via Named Pipe!");
                while (_pipeStream.IsConnected && !_isDisposed)
                {
                    string? incomingMessage = await pipeReader.ReadLineAsync();
                    if (incomingMessage == null) break;

                    string response = ProcessJsonRpcMessage(incomingMessage);
                    if (!string.IsNullOrEmpty(response))
                    {
                        await pipeWriter.WriteLineAsync(response);
                    }
                }
            }
            catch (Exception)
            {
            }
            finally
            {
                _pipeStream?.Dispose();
                _pipeStream = null;
                await Task.Delay(1000);
            }
        }
    }

    public string ProcessJsonRpcMessage(string rawJson)
    {
        if (string.IsNullOrWhiteSpace(rawJson)) return "";

        try
        {
            using var jsonDocument = JsonDocument.Parse(rawJson);
            var rootElement = jsonDocument.RootElement;

            object? messageId = null;
            if (rootElement.TryGetProperty("id", out var idProp))
            {
                messageId = idProp.ValueKind == JsonValueKind.Number ? idProp.GetInt64() : idProp.GetString();
            }

            string methodName = rootElement.TryGetProperty("method", out var methodProp) ? methodProp.GetString() ?? "" : "";

            if (methodName.StartsWith("notifications/"))
            {
                return "";
            }

            object? resultData = null;
            McpError? errorData = null;

            switch (methodName)
            {
                case "initialize":
                    resultData = new McpInitializeResult();
                    break;

                case "ping":
                    resultData = new { };
                    break;

                case "tools/list":
                    resultData = new { tools = McpToolRegistry.GetRegisteredTools() };
                    break;

                case "tools/call":
                    if (rootElement.TryGetProperty("params", out var callParams) &&
                        callParams.TryGetProperty("name", out var toolNameProp))
                    {
                        string toolName = toolNameProp.GetString() ?? "";
                        var argumentsElement = callParams.TryGetProperty("arguments", out var argProp) ? argProp.Clone() : default;
                        if (System.Windows.Application.Current != null)
                        {
                            resultData = System.Windows.Application.Current.Dispatcher.Invoke(() =>
                                McpToolExecutor.ExecuteTool(toolName, argumentsElement, _viewModel));
                        }
                        else
                        {
                            resultData = McpToolExecutor.ExecuteTool(toolName, argumentsElement, _viewModel);
                        }
                    }
                    else
                    {
                        errorData = new McpError(-32602, "Invalid params for tools/call");
                    }
                    break;

                case "resources/list":
                    resultData = new { resources = McpToolRegistry.GetRegisteredResources() };
                    break;

                case "resources/read":
                    if (System.Windows.Application.Current != null)
                    {
                        var rootClone = rootElement.Clone();
                        resultData = System.Windows.Application.Current.Dispatcher.Invoke(() => ProcessResourceRead(rootClone));
                    }
                    else
                    {
                        resultData = ProcessResourceRead(rootElement);
                    }
                    break;

                case "prompts/list":
                    resultData = new { prompts = McpToolRegistry.GetRegisteredPrompts() };
                    break;

                default:
                    errorData = new McpError(-32601, $"Method '{methodName}' not found.");
                    break;
            }

            var responseMessage = new McpResponse
            {
                Id = messageId,
                Result = resultData,
                Error = errorData
            };

            return JsonSerializer.Serialize(responseMessage);
        }
        catch (Exception parseException)
        {
            var parseErrorResponse = new McpResponse
            {
                Error = new McpError(-32700, $"Parse error: {parseException.Message}")
            };
            return JsonSerializer.Serialize(parseErrorResponse);
        }
    }

    private object ProcessResourceRead(JsonElement rootElement)
    {
        string requestedUri = "";
        if (rootElement.TryGetProperty("params", out var resourceParams) &&
            resourceParams.TryGetProperty("uri", out var uriProp))
        {
            requestedUri = uriProp.GetString() ?? "";
        }

        string resourceText = requestedUri switch
        {
            "engine://scene/active" => JsonSerializer.Serialize(SceneDto.FromScene(_viewModel.ActiveScene)),
            "engine://scene/selected" => _viewModel.SelectedEntity != null ? JsonSerializer.Serialize(EntityDto.FromEntity(_viewModel.SelectedEntity)) : "{}",
            "engine://assets/catalog" => JsonSerializer.Serialize(AssetDatabaseService.FlattenAssets(_viewModel.AssetItems).Select(a => new { a.Name, a.Category, a.RelativePath, a.FullPath })),
            "engine://telemetry/stats" => JsonSerializer.Serialize(new
            {
                fps = _viewModel.MeasuredFps,
                frameTimeMs = _viewModel.MeasuredFrameTimeMs,
                entities = _viewModel.ActiveScene.RootEntities.Count,
                nativeEntities = _viewModel.Host?.EntityCount ?? (uint)_viewModel.ActiveScene.RootEntities.Count,
                frameArenaBytes = _viewModel.Host?.FrameArenaUsed ?? 0
            }),
            "engine://console/logs" => string.Join("\n", _viewModel.ConsoleLogs),
            _ => "{}"
        };

        return new
        {
            contents = new[]
            {
                new { uri = requestedUri, mimeType = "application/json", text = resourceText }
            }
        };
    }

    public void Dispose()
    {
        _isDisposed = true;
        _pipeStream?.Dispose();
    }
}
