#pragma once

namespace {

struct ignore {
    void operator()(const std::error_code& /* ec */) {}
    void operator()(const std::error_code& /* ec */) const {}
};

}
