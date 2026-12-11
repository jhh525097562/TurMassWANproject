package cleandata

// CleanDataIntf
type CleanDataIntf interface {
	Init() error
	Uninit()
}

// NewCleanData
func NewCleanData() CleanDataIntf {
	return &CleanData{}
}
