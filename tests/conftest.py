def pytest_addoption(parser):
    parser.addoption("--ip", default=None, help="Map device IP address (device tests are skipped without it)")
    parser.addoption("--login", default="admin", help="Web login (default: admin)")
    parser.addoption("--password", default="admin", help="Web password (default: admin)")
