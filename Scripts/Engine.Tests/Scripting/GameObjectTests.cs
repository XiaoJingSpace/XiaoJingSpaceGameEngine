using Xunit;
using Engine;

namespace Engine.Tests.Scripting
{
    public class GameObjectTests
    {
        [Fact]
        public void Create_ShouldReturnNonNullGameObject()
        {
            GameObject obj = GameObject.CreateGameObject("TestObject");
            Assert.NotNull(obj);
            Assert.Equal("TestObject", obj.name);
        }

        [Fact]
        public void ActiveSelf_ShouldBeTrueByDefault()
        {
            GameObject obj = GameObject.CreateGameObject("TestObject");
            Assert.True(obj.activeSelf);
        }

        [Fact]
        public void SetActive_ShouldChangeActiveState()
        {
            GameObject obj = GameObject.CreateGameObject("TestObject");
            obj.SetActive(false);
            Assert.False(obj.activeSelf);
            
            obj.SetActive(true);
            Assert.True(obj.activeSelf);
        }
    }
}
