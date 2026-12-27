// The spots of a line sensor, a module with several reflected light services. `srvo` is the rank of
// the service in the module: without it, a role takes the first free spot, which depends on the
// order the blocks of the program are run.
namespace modules {
    //% fixedInstance whenUsed weight=2 block="reflected light2"
    export const reflectedLight2 = new ReflectedLightClient("reflected Light2?srvo=1")
    //% fixedInstance whenUsed weight=3 block="reflected light3"
    export const reflectedLight3 = new ReflectedLightClient("reflected Light3?srvo=2")
}
