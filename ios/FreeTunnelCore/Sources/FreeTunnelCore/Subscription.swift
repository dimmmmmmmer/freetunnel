import CoreFoundation
import Foundation
import Security

public enum Subscription {
    public static let maximumBytes = 65_536
    /// The address read by the desktop's rules (`SubscriptionURL`), as a request for the
    /// system's HTTP stack. Credentials are a header of ours, never part of the URL.
    public static func request(_ text: String) throws -> URLRequest {
        guard let parsed = SubscriptionURL.parse(text), let url = URL(string: parsed.urlString)
        else { throw ClientError.invalidSource }
        var request = URLRequest(url: url)
        if let authorization = parsed.authorization {
            request.setValue(authorization, forHTTPHeaderField: "Authorization")
        }
        request.setValue("application/json", forHTTPHeaderField: "Accept")
        return request
    }
    public static func apply(_ data: Data, previous: String? = nil) throws -> String {
        let object = try document(data)
        let old = try previous.map { try Configuration($0) }
        var endpoint = old?.endpoint ?? [:]
        endpoint.merge([
            "skip_verification": false, "has_ipv6": true, "anti_dpi": false,
            "upstream_protocol": "http2", "custom_sni": "", "client_random": ""
        ]) { _, replacement in replacement }
        try applyRequired(object, to: &endpoint)
        try applyOptions(object, to: &endpoint)
        if let old {
            for key in ["has_ipv6", "anti_dpi", "upstream_protocol"] {
                endpoint[key] = old.endpoint[key]
            }
        }
        endpoint["name"] = old?.name ?? object["name"] as? String ?? object["hostname"] as? String
        if let dns = object["dns_upstreams"] as? [String], previous == nil {
            endpoint["dns_upstreams"] = dns
        }
        // Subscription responses preserve local routing and DNS preferences.
        var root = old?.rawTable ?? [:]
        root["endpoint"] = endpoint
        let result = try Configuration.serialize(root)
        _ = try Configuration(result)
        return result
    }

    private static func document(_ data: Data) throws -> [String: Any] {
        guard data.count <= maximumBytes else { throw ClientError.tooLarge }
        guard let object = try JSONSerialization.jsonObject(with: data) as? [String: Any],
            let version = object["version"] as? NSNumber,
            CFGetTypeID(version) != CFBooleanGetTypeID(),
            version.doubleValue == 1, object["skip_verification"] as? Bool != true
        else {
            throw ClientError.unsupportedFormat
        }
        let stringFields = [
            "hostname", "address", "username", "password", "name", "certificate", "custom_sni",
            "client_random_prefix", "client_random_auth_key", "upstream_protocol", "tls_profile"
        ]
        for key in stringFields {
            if let value = object[key], !(value is String) { throw ClientError.invalidConfig }
        }
        if let value = object["skip_verification"],
            CFGetTypeID(value as CFTypeRef) != CFBooleanGetTypeID() {
            throw ClientError.invalidConfig
        }
        if let value = object["dns_upstreams"], !(value is [String]) {
            throw ClientError.invalidConfig
        }
        return object
    }

    private static func applyRequired(_ object: [String: Any], to endpoint: inout [String: Any])
        throws {
        for key in ["hostname", "address", "username", "password"] {
            guard let text = object[key] as? String, !text.isEmpty, text.utf8.count <= 8192,
                !text.unicodeScalars.contains(where: { $0.value < 32 || $0.value == 127 })
            else {
                throw ClientError.invalidConfig
            }
            endpoint[key == "address" ? "addresses" : key] = key == "address" ? [text] : text
        }
    }

    private static func applyOptions(_ object: [String: Any], to endpoint: inout [String: Any])
        throws {
        for key in ["has_ipv6", "anti_dpi"] {
            if let value = object[key] {
                guard let boolean = value as? NSNumber, CFGetTypeID(boolean) == CFBooleanGetTypeID()
                else {
                    throw ClientError.invalidConfig
                }
                endpoint[key] = boolean.boolValue
            }
        }
        if let proto = object["upstream_protocol"] as? String {
            guard ["http2", "http3"].contains(proto) else { throw ClientError.invalidConfig }
            endpoint["upstream_protocol"] = proto
        }
        if let value = object["client_random_auth_key"] {
            let key = try Configuration.authKey(value)
            if key.isEmpty {
                endpoint.removeValue(forKey: "client_random_auth_key")
            } else {
                endpoint["client_random_auth_key"] = key
            }
        }
        if let value = object["tls_profile"] as? String {
            guard let profile = TlsProfiles.canonical(value) else { throw ClientError.invalidConfig }
            if profile == TlsProfiles.defaultProfile {
                endpoint.removeValue(forKey: "tls_profile")
            } else {
                endpoint["tls_profile"] = profile
            }
        }
        endpoint["custom_sni"] = object["custom_sni"] as? String ?? ""
        endpoint["certificate"] = try certificates(object["certificate"] as? String ?? "")
        endpoint["client_random"] = try clientRandom(
            object["client_random_prefix"] as? String ?? "")
    }

    static func clientRandom(_ prefix: String) throws -> String {
        let pattern = "^(?:[0-9a-fA-F]{2}){1,32}(?:/(?:[0-9a-fA-F]{2}){1,32})?$"
        guard prefix.isEmpty || prefix.range(of: pattern, options: .regularExpression) != nil else {
            throw ClientError.invalidConfig
        }
        return prefix.lowercased()
    }

    static func certificates(_ text: String) throws -> String {
        if text.isEmpty { return "" }
        let pattern = "-----BEGIN CERTIFICATE-----([A-Za-z0-9+/=\\s]+)-----END CERTIFICATE-----"
        let regex = try NSRegularExpression(pattern: pattern)
        let matches = regex.matches(in: text, range: NSRange(text.startIndex..., in: text))
        guard !matches.isEmpty, matches.count <= 8 else { throw ClientError.invalidConfig }
        return try matches.map { match in
            guard let bodyRange = Range(match.range(at: 1), in: text),
                let fullRange = Range(match.range, in: text),
                let der = Data(base64Encoded: String(text[bodyRange]).filter { !$0.isWhitespace }),
                SecCertificateCreateWithData(nil, der as CFData) != nil
            else { throw ClientError.invalidConfig }
            return String(text[fullRange])
        }.joined(separator: "\n")
    }
}
