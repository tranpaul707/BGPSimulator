#pragma once
#include <vector>
#include <unordered_map>
#include <string>

struct ASGraph {
	private:
	    std::vector<std::vector<int>> providers_; /* the providers given ith customer */
	    std::vector<std::vector<int>> customers_; /* the customers given ith provider */
	    std::vector<std::vector<int>> peers_; /* Nodes that share edges but aren't providers or customers */

	public:
	    /* Constructor */
	    ASGraph() = default;
	    /* Destructor not needed, vector handles its own dynamic memory */
	
	    /* Public Methods for Vector Usage */
	    int add_asn(int asn){
		    auto it = asn_to_index.find(asn);
	
		    if (it != asn_to_index.end()){
			    return it->second;
		    }
	
		    int idx = asn_to_index.size();
		    asn_to_index[asn] = idx;
		    index_to_asn.push_back(asn);
	
		    providers_.push_back({});
		    customers_.push_back({});
		    peers_.push_back({});
	
		    return idx;
	    }
		

	    void add_edge(int u, int v, int rel){
		    if (rel == -1){
			    providers_[u].push_back(v);
			    customers_[v].push_back(u);
		    }	    
	
		    else if (rel == 1){
			    customers_[u].push_back(v);
			    providers_[v].push_back(u);
		    }	
	 	    
		    else if (rel == 0){
			    peers_[u].push_back(v);
			    peers_[v].push_back(u);
		    }
	    }
	    
	    void reserve(size_t n){
		    providers_.reserve(n);
		    customers_.reserve(n);
		    peers_.reserve(n);
	    }

	    int size() const{
		    return providers_.size();
	    }

	    std::vector<int> get_provider(int node) const{
		    return providers_[node];
	    }

	    std::vector<int> get_customer(int node) const{
		    return customers_[node];
	    }

	    std::vector<int> get_peer(int node) const{
		    return peers_[node];
	    }
            std::unordered_map<int,int> asn_to_index; /* Returns index from ASNode */
            std::vector<int> index_to_asn; /* Return ASNode from index */
	    
};
