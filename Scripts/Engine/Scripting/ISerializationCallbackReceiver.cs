namespace Engine
{
    /// <summary>
    /// Interface for objects that need to control their serialization
    /// Unity-compatible API
    /// </summary>
    public interface ISerializationCallbackReceiver
    {
        /// <summary>
        /// Implement this method to receive a callback before Unity serializes your object.
        /// </summary>
        void OnBeforeSerialize();

        /// <summary>
        /// Implement this method to receive a callback after Unity deserializes your object.
        /// </summary>
        void OnAfterDeserialize();
    }
}
