// Unit tests for the pure-logic Geodesy module (no Arduino/hardware deps).
// Reference values were produced by the Vincenty/WGS-84 implementation itself
// and cross-checked against known geodesic distances.
#include <unity.h>
#include "Geodesy.h"

void setUp(void) {}
void tearDown(void) {}

void test_vincenty_equator_one_degree(void)
{
    VincentyResult r = VincentyDistance(0.0, 0.0, 0.0, 1.0);
    TEST_ASSERT_TRUE(r.isValid);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 111319.490793226, r.distance_m);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 90.0, r.fwd_azimuth);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 90.0, r.rev_azimuth);
}

void test_vincenty_london_to_paris(void)
{
    VincentyResult r = VincentyDistance(51.5074, -0.1278, 48.8566, 2.3522);
    TEST_ASSERT_TRUE(r.isValid);
    TEST_ASSERT_FLOAT_WITHIN(0.001, 343923.120090686, r.distance_m);
}

void test_vincenty_coincident_points(void)
{
    VincentyResult r = VincentyDistance(0.0, 0.0, 0.0, 0.0);
    TEST_ASSERT_TRUE(r.isValid);
    TEST_ASSERT_FLOAT_WITHIN(0.0001, 0.0, r.distance_m);
}

void test_vincenty_rejects_out_of_range_latitude(void)
{
    VincentyResult r = VincentyDistance(91.0, 0.0, 0.0, 0.0);
    TEST_ASSERT_FALSE(r.isValid);
}

void test_radio_horizon(void)
{
    TEST_ASSERT_FLOAT_WITHIN(0.001, 0.0, RadioHorizon(0.0));
    TEST_ASSERT_FLOAT_WITHIN(0.001, 4124.119946526, RadioHorizon(1.0));
    TEST_ASSERT_FLOAT_WITHIN(0.001, 41241.199465260, RadioHorizon(100.0));
}

void test_is_valid_locator(void)
{
    TEST_ASSERT_TRUE(IsValidLocator("AA00"));
    TEST_ASSERT_TRUE(IsValidLocator("AA00aa"));
    TEST_ASSERT_FALSE(IsValidLocator("XX00"));   // field letters limited to A-R
    TEST_ASSERT_FALSE(IsValidLocator("AA0"));    // wrong length
    TEST_ASSERT_FALSE(IsValidLocator("AA00a"));  // wrong length
    TEST_ASSERT_FALSE(IsValidLocator(NULL));
}

void test_qra_to_latlong(void)
{
    LatLong ll = QRAtoLatLong("AA00");
    TEST_ASSERT_TRUE(ll.isValid);
    TEST_ASSERT_FLOAT_WITHIN(0.000001, -89.5, ll.latitude);
    TEST_ASSERT_FLOAT_WITHIN(0.000001, -179.0, ll.longitude);

    ll = QRAtoLatLong("AA00aa");
    TEST_ASSERT_TRUE(ll.isValid);
    TEST_ASSERT_FLOAT_WITHIN(0.000001, -89.979166667, ll.latitude);
    TEST_ASSERT_FLOAT_WITHIN(0.000001, -179.958333333, ll.longitude);

    TEST_ASSERT_FALSE(QRAtoLatLong("ZZ00").isValid);
}

int main(int argc, char **argv)
{
    UNITY_BEGIN();
    RUN_TEST(test_vincenty_equator_one_degree);
    RUN_TEST(test_vincenty_london_to_paris);
    RUN_TEST(test_vincenty_coincident_points);
    RUN_TEST(test_vincenty_rejects_out_of_range_latitude);
    RUN_TEST(test_radio_horizon);
    RUN_TEST(test_is_valid_locator);
    RUN_TEST(test_qra_to_latlong);
    return UNITY_END();
}