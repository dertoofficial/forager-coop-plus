// Compile the actual transport here to exercise the internal receive loops without advertising a LAN server.
#include "../src/net.cpp"
#include <iostream>
#include <stdexcept>

namespace coop {
void Log(const char*,...) {}
namespace steam {
bool Ready() {return false;}
bool IsAccepted(uint64_t) {return false;}
bool ReadP2P(std::vector<uint8_t>*,uint64_t*) {return false;}
bool SendP2P(uint64_t,const void*,uint32_t) {return false;}
void CloseP2P(uint64_t) {}
}
namespace net {
namespace {
void Require(bool ok,const char* test) {
    if (!ok) {std::cerr<<"FAIL "<<test<<"\n";std::exit(1);}
}
template<class Test>
bool Wait(Test check) {
    for(int i=0;i<300;++i) {
        if (check()) return true;
        Sleep(5);
    }
    return false;
}
FramePtr ReadFrame(SOCKET s) {
    uint8_t header[4];
    Require(RecvExact(s,header,4),"response header");
    auto frame=std::make_shared<std::vector<uint8_t>>(BodySize(header));
    Require(frame->size()<=1024 && RecvExact(s,frame->data(),frame->size()),"response body");
    return frame;
}
void Loopback(uint32_t version,int count) {
    SOCKET listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    int size=sizeof(addr);
    Require(bind(listener,reinterpret_cast<sockaddr*>(&addr),size)==0 &&
            listen(listener,1)==0 && getsockname(listener,reinterpret_cast<sockaddr*>(&addr),&size)==0,"open loopback");
    Connection client;
    client.socket=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    SetTimeout(client.socket,SO_RCVTIMEO,2500);
    Require(connect(client.socket,reinterpret_cast<sockaddr*>(&addr),size)==0,"local connect");
    SOCKET accepted=accept(listener,nullptr,nullptr);
    closesocket(listener);
    Require(accepted!=INVALID_SOCKET,"accept");
    SetTimeout(accepted,SO_RCVTIMEO,2500);
    auto server=NewConnection(accepted,0,static_cast<PeerId>(count),false);
    {std::lock_guard<std::mutex> guard(g_lock);g_connections.push_back(server);}
    std::thread writer(WriterLoop,server);
    std::thread reader(ReceiveLoop,server);
    Require(Write(client,*Greeting()),"send greeting");
    const auto hello=ReadFrame(client.socket);
    Require(rules::Compatible(hello->data(),hello->size(),rules::kProtocol),"host announces build first");
    Require(Peers().empty() && !Send(3,nullptr,0),"no world before confirmation");
    if(version==22) Require(Write(client,*Frame(30,"old",3)),"legacy introduction");
    else Require(Write(client,*Frame(rules::kVersionFrame,&version,sizeof(version))),"send version");
    if(version!=rules::kProtocol) {
        Require(Wait([&]{return server->dropped.load();}) && !server->greeted && !IsConnected(),"refuse mismatched link");
        std::cout<<"PASS loopback refuses "<<version<<" before session"<<std::endl;
    } else {
        Require(Wait([]{return IsConnected();}),"matching link");
        Require(Write(client,*Frame(30,"test",4)),"introduction");
        std::vector<Message> inbox;
        Require(Wait([&]{Drain(inbox);return !inbox.empty();}) && inbox[0].type==30 && inbox[0].payload.size()==4,
            "matching guest accepted");
        Probe();
        auto ping=ReadFrame(client.socket);
        Require(ping->size()==5 && ping->at(0)==kProbe,"ping challenge");
        Sleep(30);
        Require(Write(client,*Frame(kReply,ping->data()+1,4)),"ping reply");
        Require(Wait([&]{return PingMs(server->id)>=0;}),"round-trip sample");
        std::cout<<"PASS loopback protocol "<<version<<" and ping "<<PingMs(server->id)<<" ms\n";
    }
    shutdown(client.socket,SD_BOTH);
    closesocket(client.socket);
    client.socket=INVALID_SOCKET;
    Require(Wait([&]{return server->dropped.load();}),"server closed after test peer left");
    writer.join();
    reader.join();
    Require(Peers().empty(),"link cleanup");
}
// Real TCP streams on loopback, no Steam account or game files required.
void Capacity(int limit) {
    g_maxGuests=limit;
    const std::atomic<unsigned> generation{1};
    SOCKET listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    int bytes=sizeof(addr);
    Require(bind(listener,reinterpret_cast<sockaddr*>(&addr),bytes)==0 && listen(listener,limit)==0 &&
        getsockname(listener,reinterpret_cast<sockaddr*>(&addr),&bytes)==0,"capacity listener");
    std::vector<std::thread> workers;
    std::vector<ConnectionPtr> clients;
    auto join=[&] {
        auto client=NewConnection(socket(AF_INET,SOCK_STREAM,IPPROTO_TCP),0,0,false);
        SetTimeout(client->socket,SO_RCVTIMEO,2500);
        Require(connect(client->socket,reinterpret_cast<sockaddr*>(&addr),bytes)==0,"connect guest");
        auto socketIn=accept(listener,nullptr,nullptr);
        Require(socketIn!=INVALID_SOCKET,"accept guest");
        auto server=AddGuest(socketIn,0,1,generation);
        Require(server && server->id!=kHostPeer,"allocate slot");
        workers.emplace_back(WriterLoop,server);
        workers.emplace_back(ReceiveLoop,server);
        Require(Write(*client,*Greeting()),"capacity greeting");
        auto hello=ReadFrame(client->socket);
        Require(rules::Compatible(hello->data(),hello->size(),rules::kProtocol),"capacity protocol");
        Require(Write(*client,*Frame(rules::kVersionFrame,&rules::kProtocol,4)) &&
                Wait([&]{return server->greeted.load();}),"capacity handshake");
        clients.push_back(client);
    };
    for (int i=0;i<limit;++i) join();
    Require(!AddGuest(INVALID_SOCKET,123,1,generation),"no extra Steam slot when TCP full");
    auto peers=Peers();
    std::sort(peers.begin(),peers.end());
    Require(int(peers.size())==limit && std::adjacent_find(peers.begin(),peers.end())==peers.end(),"unique peers");
    shutdown(clients.front()->socket,SD_BOTH);
    clients.erase(clients.begin());
    Require(Wait([&]{return int(Peers().size())==limit-1;}),"drop frees slot");
    join();
    Require(Send(200,"all",3),"broadcast");
    for (auto& client:clients) {
        const auto packet=ReadFrame(client->socket);
        Require(packet->size()==4 && packet->at(0)==200 && !memcmp(packet->data()+1,"all",3),"delivery");
        shutdown(client->socket,SD_BOTH);
    }
    closesocket(listener);
    for (auto& worker:workers) worker.join();
    Require(Peers().empty(),"capacity cleanup");
    std::cout<<"PASS "<<limit<<" simultaneous TCP guests, full lobby, reconnect, broadcast"<<std::endl;
}
void SimulateSteam() {
    auto server=NewConnection(INVALID_SOCKET,1,5,false);
    auto hello=Greeting();
    Require(FeedSteam(server,{hello->begin(),hello->begin()+3}) && !server->greeted,"partial frame");
    std::vector<uint8_t> rest(hello->begin()+3,hello->end());
    auto version=Frame(rules::kVersionFrame,&rules::kProtocol,4);
    rest.insert(rest.end(),version->begin(),version->end());
    Require(FeedSteam(server,rest) && server->greeted,"fragmented Steam transport");
    std::cout<<"PASS Steam frame reassembly (simulated transport)\n";
}
}
void RunTests() {
    Require(Startup(),"winsock");
    SetProtocol(rules::kProtocol);
    Loopback(22,1);
    Loopback(23,2);
    Loopback(24,1);
    Loopback(25,1);
    Loopback(rules::kProtocol,3);
    Require(rules::GuestLimit("7")==7 && rules::GuestLimit("8")==3 && rules::GuestLimit("2x")==3 &&
            rules::GuestLimit(nullptr)==3 && rules::GuestLimit("1")==1,"guest configuration");
    Capacity(rules::kDefaultGuests);
    Capacity(rules::kExperimentalGuests);
    SimulateSteam();
    auto guest = NewConnection(INVALID_SOCKET, 4, 0, false);
    guest->greeted = true;
    for (size_t i = 0; i < kDrainMessages + 5; ++i) {
        const uint8_t body[] = {200, static_cast<uint8_t>(i)};
        Deliver(guest, body, sizeof(body));
    }
    std::vector<Message> batch;
    Drain(batch);
    Require(batch.size() == kDrainMessages && g_inboxBytes == 5, "bounded incoming batch");
    Drain(batch);
    Require(batch.size() == kDrainMessages + 5 && g_incoming[guest->id].messages == 0 && g_inboxBytes == 0,
            "incoming accounting after drain");
    for (size_t i = 0; i < batch.size(); ++i) {
        Require(batch[i].from == guest->id && batch[i].payload.at(0) == static_cast<uint8_t>(i), "inbox FIFO");
    }
    std::cout << "PASS bounded incoming batch preserves message order\n";
}
}
}
int main() {
    std::thread([] {Sleep(15000); std::cerr<<"FAIL network timeout\n"; std::_Exit(2);}).detach();
    coop::net::RunTests();
}
