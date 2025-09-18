
float WaveSurface::getWaveHeight(float x, float z) const {
    float waves = 0.0f;

    for (int i = 0; i < N_WAVES; ++i) {
        float s = dirX[i] * x + dirZ[i] * z;
        waves += m_a[i] * sinf(k[i] * s - w[i] * m_time);
    }

    return waves;
}
