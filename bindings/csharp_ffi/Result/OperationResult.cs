namespace CSharpFfi.Result
{
    /// <summary>
    /// 1. Explicit managed operation result projection.
    /// 1.1. Maps to Expanded Matrix 1.6.2.
    /// </summary>
    public readonly record struct OperationResult(ResultCode Code)
    {
        public bool Ok => Code == ResultCode.Ok;
    }
}