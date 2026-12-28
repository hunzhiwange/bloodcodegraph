function pong() { return finish(); }
function finish() {}
bus.once('ping', pong);
