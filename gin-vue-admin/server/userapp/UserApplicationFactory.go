package userapp

// CreateUserApplication
func CreateUserApplication(application ApplicationMode) UserApplication {
	switch application {
	case STANDARD:
		return NewStandardApplication()
	case MQTT_ROUTE:
		return NewMqttRoute()
	default:
		return nil
	}
}
