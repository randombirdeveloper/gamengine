using System.Text.Json.Serialization;

namespace GameEngine.Editor.Services;

public sealed class McpRequest
{
    [JsonPropertyName("jsonrpc")]
    public string JsonRpc { get; set; } = "2.0";

    [JsonPropertyName("id")]
    public object? Id { get; set; }

    [JsonPropertyName("method")]
    public string Method { get; set; } = "";

    [JsonPropertyName("params")]
    public object? Params { get; set; }
}

public sealed class McpResponse
{
    [JsonPropertyName("jsonrpc")]
    public string JsonRpc { get; set; } = "2.0";

    [JsonPropertyName("id")]
    public object? Id { get; set; }

    [JsonPropertyName("result")]
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public object? Result { get; set; }

    [JsonPropertyName("error")]
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public McpError? Error { get; set; }
}

public sealed class McpError
{
    [JsonPropertyName("code")]
    public int Code { get; set; }

    [JsonPropertyName("message")]
    public string Message { get; set; } = "";

    [JsonPropertyName("data")]
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public object? Data { get; set; }

    public McpError(int errorCode = -32603, string errorMessage = "Internal error")
    {
        Code = errorCode;
        Message = errorMessage;
    }
}

public sealed class McpServerInfo
{
    [JsonPropertyName("name")]
    public string Name { get; set; } = "Aether-GameEngine-MCP";

    [JsonPropertyName("version")]
    public string Version { get; set; } = "2.0.0";
}

public sealed class McpServerCapabilities
{
    [JsonPropertyName("tools")]
    public object Tools { get; set; } = new { listChanged = false };

    [JsonPropertyName("resources")]
    public object Resources { get; set; } = new { subscribe = false, listChanged = false };

    [JsonPropertyName("prompts")]
    public object Prompts { get; set; } = new { listChanged = false };
}

public sealed class McpInitializeResult
{
    [JsonPropertyName("protocolVersion")]
    public string ProtocolVersion { get; set; } = "2024-11-05";

    [JsonPropertyName("capabilities")]
    public McpServerCapabilities Capabilities { get; set; } = new();

    [JsonPropertyName("serverInfo")]
    public McpServerInfo ServerInfo { get; set; } = new();
}

public sealed class McpToolDefinition
{
    [JsonPropertyName("name")]
    public string Name { get; set; } = "";

    [JsonPropertyName("description")]
    public string Description { get; set; } = "";

    [JsonPropertyName("inputSchema")]
    public object InputSchema { get; set; } = new { type = "object", properties = new { } };

    public McpToolDefinition(string toolName, string descriptionText, object? schema = null)
    {
        Name = toolName;
        Description = descriptionText;
        InputSchema = schema ?? new { type = "object", properties = new { } };
    }
}

public sealed class McpContent
{
    [JsonPropertyName("type")]
    public string Type { get; set; } = "text";

    [JsonPropertyName("text")]
    public string Text { get; set; } = "";

    public McpContent(string contentText, string contentType = "text")
    {
        Text = contentText;
        Type = contentType;
    }
}

public sealed class McpToolCallResult
{
    [JsonPropertyName("content")]
    public List<McpContent> Content { get; set; } = [];

    [JsonPropertyName("isError")]
    public bool IsError { get; set; }

    public static McpToolCallResult Success(string textMessage)
    {
        return new McpToolCallResult
        {
            Content = [new McpContent(textMessage)],
            IsError = false
        };
    }

    public static McpToolCallResult Failure(string errorMessage)
    {
        return new McpToolCallResult
        {
            Content = [new McpContent(errorMessage)],
            IsError = true
        };
    }
}

public sealed class McpResourceDefinition
{
    [JsonPropertyName("uri")]
    public string Uri { get; set; } = "";

    [JsonPropertyName("name")]
    public string Name { get; set; } = "";

    [JsonPropertyName("description")]
    public string Description { get; set; } = "";

    [JsonPropertyName("mimeType")]
    public string MimeType { get; set; } = "application/json";

    public McpResourceDefinition(string resourceUri, string resourceName, string descriptionText, string mime = "application/json")
    {
        Uri = resourceUri;
        Name = resourceName;
        Description = descriptionText;
        MimeType = mime;
    }
}

public sealed class McpPromptDefinition
{
    [JsonPropertyName("name")]
    public string Name { get; set; } = "";

    [JsonPropertyName("description")]
    public string Description { get; set; } = "";

    public McpPromptDefinition(string promptName, string descriptionText)
    {
        Name = promptName;
        Description = descriptionText;
    }
}
