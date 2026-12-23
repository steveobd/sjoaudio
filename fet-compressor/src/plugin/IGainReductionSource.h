#pragma once

class IGainReductionSource
{
public:
    virtual ~IGainReductionSource() = default;

    // Safe to call from any thread. Positive: 6 means 6 dB of reduction.
    virtual float getGainReductionDb() const = 0;
};
