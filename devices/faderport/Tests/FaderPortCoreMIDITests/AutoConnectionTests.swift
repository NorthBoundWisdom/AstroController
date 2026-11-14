import FaderPortCoreMIDI
import Testing

struct AutoConnectionTests {
    @Test func selectsPreferredOrSingleOnlineDevice() {
        #expect(FaderPortAutoConnection.selectInput(preferred: 10, online: [10, 20]) == 10)
        #expect(FaderPortAutoConnection.selectInput(preferred: 10, online: [20]) == nil)
        #expect(FaderPortAutoConnection.selectInput(preferred: nil, online: [20]) == 20)
        #expect(FaderPortAutoConnection.selectInput(preferred: nil, online: [10, 20]) == nil)
        #expect(FaderPortAutoConnection.selectInput(preferred: nil, online: []) == nil)
    }
}
