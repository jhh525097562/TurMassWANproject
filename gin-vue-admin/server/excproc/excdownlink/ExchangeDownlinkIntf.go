package excdownlink

// 交换服务下行消息处理接口
type ExchangeDownlinkIntf interface {
	Init() error
	Uninit()
	Process(data []byte)
}

// 新建交换服务下行消息处理
func NewExchangeDownlink() ExchangeDownlinkIntf {
	return &ExchangeDownlink{}
}
